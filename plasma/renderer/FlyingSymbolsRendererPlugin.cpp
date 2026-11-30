#include "FlyingSymbolItem.h"

#include <QQmlExtensionPlugin>
#include <qqml.h>

class FlyingSymbolsRendererPlugin final : public QQmlExtensionPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QQmlExtensionInterface_iid)

public:
    void registerTypes(const char *uri) override
    {
        qmlRegisterType<FlyingSymbolItem>(uri, 1, 0, "FlyingSymbolItem");
    }
};

#include "FlyingSymbolsRendererPlugin.moc"
