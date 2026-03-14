#ifndef SYSTEMINTEGRATION_H
#define SYSTEMINTEGRATION_H

#include <QString>

class SystemIntegration
{
public:
    // Register or unregister application autostart
    static bool registerAutoStart(bool enable);

    // Register or unregister protocol handler for vpn://
    static bool registerProtocolHandler(bool enable);

    // Other integration helpers can be added here
};

#endif // SYSTEMINTEGRATION_H