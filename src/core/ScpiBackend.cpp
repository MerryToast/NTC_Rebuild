#include "ScpiBackend.h"

namespace ntc {
namespace usg {

namespace {

constexpr qint32 kViSuccess = 0;
constexpr qint32 kViSuccessMaxCnt = 0x3FFF0006;
constexpr qint32 kViErrorRsrcNfound = static_cast<qint32>(0xBFFF0011u);
constexpr qint32 kViErrorTmo = static_cast<qint32>(0xBFFF0015u);

constexpr quint32 kViAttrSendEndEn = 0x3FFF0016u;
constexpr quint32 kViAttrTermChar = 0x3FFF0018u;
constexpr quint32 kViAttrTmoValue = 0x3FFF001Au;
constexpr quint32 kViAttrTermCharEn = 0x3FFF0038u;

constexpr int kViFindBufLen = 256;
constexpr quint32 kViNoLock = 0u;
constexpr quint64 kViTrue = 1u;

constexpr int kReadChunkBytes = 4096;
constexpr int kMaxResponseBytes = 65536;

} // namespace

VisaScpiBackend::~VisaScpiBackend()
{
    close();
    if (m_rm != 0 && m_viClose) {
        m_viClose(m_rm);
        m_rm = 0;
    }
}

bool VisaScpiBackend::ensureLoaded(QString *error)
{
    if (m_loaded && m_rm != 0)
        return true;

    if (!m_loaded) {
        if (!m_lib)
            m_lib.reset(new QLibrary);
        m_lib->setFileName(QStringLiteral("visa64"));
        if (!m_lib->load()) {
            m_lib.reset();
            if (error) {
                *error = QStringLiteral("未检测到 VISA 运行库 (visa64.dll)，请安装 NI-VISA 或优利德 UNI-T Device Manager 驱动。");
            }
            return false;
        }

        m_viOpenDefaultRM = reinterpret_cast<FnViOpenDefaultRM>(m_lib->resolve("viOpenDefaultRM"));
        m_viFindRsrc = reinterpret_cast<FnViFindRsrc>(m_lib->resolve("viFindRsrc"));
        m_viFindNext = reinterpret_cast<FnViFindNext>(m_lib->resolve("viFindNext"));
        m_viOpen = reinterpret_cast<FnViOpen>(m_lib->resolve("viOpen"));
        m_viClose = reinterpret_cast<FnViClose>(m_lib->resolve("viClose"));
        m_viSetAttribute = reinterpret_cast<FnViSetAttribute>(m_lib->resolve("viSetAttribute"));
        m_viStatusDesc = reinterpret_cast<FnViStatusDesc>(m_lib->resolve("viStatusDesc"));
        m_viRead = reinterpret_cast<FnViRead>(m_lib->resolve("viRead"));
        m_viWrite = reinterpret_cast<FnViWrite>(m_lib->resolve("viWrite"));
        m_viClear = reinterpret_cast<FnViClear>(m_lib->resolve("viClear"));

        if (!m_viOpenDefaultRM || !m_viFindRsrc || !m_viFindNext || !m_viOpen || !m_viClose
            || !m_viSetAttribute || !m_viStatusDesc || !m_viRead || !m_viWrite || !m_viClear) {
            m_lib->unload();
            m_lib.reset();
            if (error) {
                *error = QStringLiteral("VISA 运行库 (visa64.dll) 导出符号不完整，请检查 VISA 驱动安装。");
            }
            return false;
        }
        m_loaded = true;
    }

    if (m_rm == 0) {
        const ViStatus status = m_viOpenDefaultRM(&m_rm);
        if (status < kViSuccess || m_rm == 0) {
            m_rm = 0;
            if (error)
                *error = formatVisaError(0, status, QStringLiteral("初始化 VISA 资源管理器"));
            return false;
        }
    }
    return true;
}

QString VisaScpiBackend::formatVisaError(ViObject object, ViStatus status, const QString &action) const
{
    QString desc;
    if (m_viStatusDesc) {
        char buf[256] = {};
        if (m_viStatusDesc(object != 0 ? object : m_rm, status, buf) >= kViSuccess) {
            buf[sizeof(buf) - 1] = '\0';
            desc = QString::fromLocal8Bit(buf).trimmed();
        }
    }
    const QString codeHex = QStringLiteral("0x%1")
                                .arg(static_cast<quint32>(status), 8, 16, QLatin1Char('0'))
                                .toUpper();
    QString msg = desc.isEmpty()
                      ? QStringLiteral("%1失败 (%2)").arg(action, codeHex)
                      : QStringLiteral("%1失败 (%2: %3)").arg(action, codeHex, desc);
    if (status == kViErrorTmo)
        msg = QStringLiteral("仪器响应超时：%1").arg(msg);
    return msg;
}

bool VisaScpiBackend::listResources(QStringList *resources, QString *error)
{
    if (resources)
        resources->clear();
    if (!ensureLoaded(error))
        return false;

    ViFindList findList = 0;
    ViUInt32 count = 0;
    char desc[kViFindBufLen] = {};
    const ViStatus status = m_viFindRsrc(m_rm, "USB?*INSTR", &findList, &count, desc);
    if (status == kViErrorRsrcNfound) {
        if (findList != 0)
            m_viClose(findList);
        return true;
    }
    if (status < kViSuccess) {
        if (findList != 0)
            m_viClose(findList);
        if (error)
            *error = formatVisaError(m_rm, status, QStringLiteral("枚举 USB-TMC 设备"));
        return false;
    }

    desc[kViFindBufLen - 1] = '\0';
    QStringList found;
    if (count > 0) {
        const QString first = QString::fromLatin1(desc).trimmed();
        if (!first.isEmpty())
            found.append(first);
    }
    for (ViUInt32 i = 1; i < count; ++i) {
        desc[0] = '\0';
        const ViStatus nextStatus = m_viFindNext(findList, desc);
        if (nextStatus < kViSuccess)
            break;
        desc[kViFindBufLen - 1] = '\0';
        const QString item = QString::fromLatin1(desc).trimmed();
        if (!item.isEmpty())
            found.append(item);
    }
    if (findList != 0)
        m_viClose(findList);

    if (resources)
        *resources = found;
    return true;
}

bool VisaScpiBackend::open(const QString &resource, int timeoutMs, QString *error)
{
    close();
    if (!ensureLoaded(error))
        return false;

    const QString trimmed = resource.trimmed();
    if (trimmed.isEmpty()) {
        if (error)
            *error = QStringLiteral("VISA 资源名称不能为空");
        return false;
    }

    const QByteArray rsrcUtf8 = trimmed.toUtf8();
    const ViUInt32 openTimeout = static_cast<ViUInt32>(qMax(timeoutMs, 1000));
    const ViStatus openStatus = m_viOpen(m_rm, rsrcUtf8.constData(), kViNoLock, openTimeout, &m_session);
    if (openStatus < kViSuccess || m_session == 0) {
        m_session = 0;
        if (error)
            *error = formatVisaError(m_rm, openStatus, QStringLiteral("打开设备 %1").arg(trimmed));
        return false;
    }

    const ViAttrState ioTimeout = static_cast<ViAttrState>(qMax(timeoutMs, 100));
    const ViStatus tmoStatus = m_viSetAttribute(m_session, kViAttrTmoValue, ioTimeout);
    if (tmoStatus < kViSuccess) {
        const QString msg = formatVisaError(m_session, tmoStatus, QStringLiteral("设置通信超时"));
        close();
        if (error)
            *error = msg;
        return false;
    }

    // Best-effort framing settings.
    m_viSetAttribute(m_session, kViAttrSendEndEn, kViTrue);
    m_viSetAttribute(m_session, kViAttrTermChar, static_cast<ViAttrState>('\n'));
    if (trimmed.endsWith(QStringLiteral("::SOCKET"), Qt::CaseInsensitive))
        m_viSetAttribute(m_session, kViAttrTermCharEn, kViTrue);
    else
        m_viClear(m_session);

    return true;
}

void VisaScpiBackend::close()
{
    if (m_session != 0 && m_viClose) {
        m_viClose(m_session);
        m_session = 0;
    }
}

bool VisaScpiBackend::write(const QByteArray &command, QString *error)
{
    if (m_session == 0) {
        if (error)
            *error = QStringLiteral("设备未连接");
        return false;
    }

    QByteArray payload = command;
    if (!payload.endsWith('\n'))
        payload.append('\n');

    int offset = 0;
    while (offset < payload.size()) {
        ViUInt32 written = 0;
        const ViStatus status = m_viWrite(
            m_session,
            reinterpret_cast<const quint8 *>(payload.constData() + offset),
            static_cast<ViUInt32>(payload.size() - offset),
            &written);
        if (status < kViSuccess) {
            if (error)
                *error = formatVisaError(m_session, status, QStringLiteral("发送 SCPI 指令"));
            return false;
        }
        if (written == 0) {
            if (error)
                *error = QStringLiteral("发送 SCPI 指令失败：写入字节数为 0");
            return false;
        }
        offset += static_cast<int>(written);
    }
    return true;
}

bool VisaScpiBackend::query(const QByteArray &command, QByteArray *response, QString *error)
{
    if (response)
        response->clear();
    if (!write(command, error))
        return false;

    QByteArray buffer;
    char chunk[kReadChunkBytes];
    ViStatus status = kViSuccess;
    do {
        ViUInt32 retCnt = 0;
        status = m_viRead(m_session, reinterpret_cast<quint8 *>(chunk), kReadChunkBytes, &retCnt);
        if (status < kViSuccess) {
            if (error)
                *error = formatVisaError(m_session, status, QStringLiteral("读取 SCPI 响应"));
            return false;
        }
        const int safeBytes = static_cast<int>(qMin<ViUInt32>(retCnt, static_cast<ViUInt32>(kReadChunkBytes)));
        if (safeBytes > 0)
            buffer.append(chunk, safeBytes);
        else if (status == kViSuccessMaxCnt)
            break;
        if (buffer.size() >= kMaxResponseBytes) {
            if (error)
                *error = QStringLiteral("读取 SCPI 响应失败：响应长度超过上限");
            return false;
        }
    } while (status == kViSuccessMaxCnt);

    while (buffer.endsWith('\n') || buffer.endsWith('\r'))
        buffer.chop(1);

    if (response)
        *response = buffer;
    return true;
}

} // namespace usg
} // namespace ntc
