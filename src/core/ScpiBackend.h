#ifndef SCPI_BACKEND_H
#define SCPI_BACKEND_H

#include <QByteArray>
#include <QLibrary>
#include <QString>
#include <QStringList>

#include <memory>

namespace ntc {
namespace usg {

// Synchronous SCPI transport interface executed on UsgController's worker thread.
class IScpiBackend
{
public:
    virtual ~IScpiBackend() = default;

    virtual bool listResources(QStringList *resources, QString *error) = 0;
    virtual bool open(const QString &resource, int timeoutMs, QString *error) = 0;
    virtual void close() = 0;
    virtual bool isOpen() const = 0;
    virtual bool write(const QByteArray &command, QString *error) = 0;
    virtual bool query(const QByteArray &command, QByteArray *response, QString *error) = 0;
};

// Runtime-loaded 64-bit VISA backend (visa64.dll) supporting USB-TMC (USB?*INSTR)
// without a compile-time import library dependency.
class VisaScpiBackend : public IScpiBackend
{
public:
    VisaScpiBackend() = default;
    ~VisaScpiBackend() override;

    bool listResources(QStringList *resources, QString *error) override;
    bool open(const QString &resource, int timeoutMs, QString *error) override;
    void close() override;
    bool isOpen() const override { return m_session != 0; }
    bool write(const QByteArray &command, QString *error) override;
    bool query(const QByteArray &command, QByteArray *response, QString *error) override;

private:
    using ViStatus = qint32;
    using ViUInt32 = quint32;
    using ViObject = quint32;
    using ViSession = quint32;
    using ViFindList = quint32;
    using ViAccessMode = quint32;
    using ViAttr = quint32;
    using ViAttrState = quint64; // Win64 VISA ABI: 64-bit ViAttrState

    using FnViOpenDefaultRM = ViStatus (*)(ViSession *vi);
    using FnViFindRsrc = ViStatus (*)(ViSession sesn, const char *expr, ViFindList *vi,
                                      ViUInt32 *retCnt, char *desc);
    using FnViFindNext = ViStatus (*)(ViFindList vi, char *desc);
    using FnViOpen = ViStatus (*)(ViSession sesn, const char *name, ViAccessMode mode,
                                  ViUInt32 timeout, ViSession *vi);
    using FnViClose = ViStatus (*)(ViObject vi);
    using FnViSetAttribute = ViStatus (*)(ViObject vi, ViAttr attrName, ViAttrState attrValue);
    using FnViStatusDesc = ViStatus (*)(ViObject vi, ViStatus status, char *desc);
    using FnViRead = ViStatus (*)(ViSession vi, quint8 *buf, ViUInt32 cnt, ViUInt32 *retCnt);
    using FnViWrite = ViStatus (*)(ViSession vi, const quint8 *buf, ViUInt32 cnt, ViUInt32 *retCnt);
    using FnViClear = ViStatus (*)(ViSession vi);

    bool ensureLoaded(QString *error);
    QString formatVisaError(ViObject object, ViStatus status, const QString &action) const;

    std::unique_ptr<QLibrary> m_lib;
    bool m_loaded = false;
    ViSession m_rm = 0;
    ViSession m_session = 0;

    FnViOpenDefaultRM m_viOpenDefaultRM = nullptr;
    FnViFindRsrc m_viFindRsrc = nullptr;
    FnViFindNext m_viFindNext = nullptr;
    FnViOpen m_viOpen = nullptr;
    FnViClose m_viClose = nullptr;
    FnViSetAttribute m_viSetAttribute = nullptr;
    FnViStatusDesc m_viStatusDesc = nullptr;
    FnViRead m_viRead = nullptr;
    FnViWrite m_viWrite = nullptr;
    FnViClear m_viClear = nullptr;
};

} // namespace usg
} // namespace ntc

#endif // SCPI_BACKEND_H
