#ifndef JJCOM_SERVICES_THEMESERVICE_H
#define JJCOM_SERVICES_THEMESERVICE_H

#include <QObject>

namespace jjcom::services {

class ThemeService : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool dark READ dark WRITE setDark NOTIFY darkChanged)
public:
    explicit ThemeService(QObject *parent = nullptr);

    bool dark() const { return m_dark; }
    void setDark(bool dark);

signals:
    void darkChanged(bool dark);

private:
    bool m_dark = true;
};

} // namespace jjcom::services

#endif
