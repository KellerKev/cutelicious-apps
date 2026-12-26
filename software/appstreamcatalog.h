#pragma once

#include "catalog.h"

#include <memory>

namespace AppStream {
class Pool;
}

// Reads the AppStream data that apt downloads together with the package lists.
class AppStreamCatalog : public Catalog
{
public:
    AppStreamCatalog();
    ~AppStreamCatalog() override;
    QList<App> load() override;
    AppDetails details(const QString &id) override;
    QSet<QString> installedPackages() override;

private:
    std::unique_ptr<AppStream::Pool> m_pool;
};
