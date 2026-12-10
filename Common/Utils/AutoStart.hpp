#pragma once
#include <QString>


inline void setAutoStart(bool autoStart)
{
    QSettings settings("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run", QSettings::NativeFormat);
    QString applicationName = QCoreApplication::applicationName();
    QString applicationPath = QCoreApplication::applicationFilePath();

    if (autoStart) 
    {
        settings.setValue(applicationName, applicationPath.replace("/", "\\"));
       
    }
    else 
    {
        settings.remove(applicationName);       
    }

}
