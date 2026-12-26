#include "updatemodel.h"

#include <QLocale>

#include <algorithm>

using namespace Qt::StringLiterals;

UpdateModel::UpdateModel(UpdateSource *source, QObject *parent)
    : QAbstractListModel(parent)
    , m_source(source)
    , m_state(u"current"_s)
{
    connect(source, &UpdateSource::found, this, &UpdateModel::show);
    connect(source, &UpdateSource::sizes, this, &UpdateModel::setSizes);
    connect(source, &UpdateSource::failed, this, [this](const QString &e) { fail(u"failed"_s, e); });
    connect(source, &UpdateSource::prepared, this, [this](const QStringList &removals) {
        m_removals = removals;
        if (removals.isEmpty())
            startInstalling();
        else
            setState(u"confirm"_s);
    });
    connect(source, &UpdateSource::progress, this, &UpdateModel::setProgress);
    connect(source, &UpdateSource::installed, this, [this](bool restartNeeded) {
        m_installed = int(m_chosen.size());
        m_restartNeeded = restartNeeded;
        setState(u"installed"_s);
    });
    connect(source, &UpdateSource::cancelled, this, [this] { setState(u"available"_s); });
    connect(source, &UpdateSource::installFailed, this, [this](const QString &e) { fail(u"installfailed"_s, e); });
}

int UpdateModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_updates.size());
}

QVariant UpdateModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid))
        return {};
    const auto &update = m_updates.at(index.row());
    switch (role) {
    case NameRole:
        return update.name;
    case VersionRole:
        return update.version;
    case SummaryRole:
        return update.summary;
    case KindRole:
        return update.kind == Update::Security ? u"security"_s
             : update.kind == Update::HeldBack ? u"heldback"_s : u"other"_s;
    case SizeRole:
        return update.size > 0 ? QLocale().formattedDataSize(update.size, 1, QLocale::DataSizeSIFormat)
                               : QString();
    }
    return {};
}

QHash<int, QByteArray> UpdateModel::roleNames() const
{
    return {{NameRole, "name"}, {VersionRole, "version"}, {SummaryRole, "summary"},
            {KindRole, "kind"}, {SizeRole, "size"}};
}

int UpdateModel::available() const
{
    return int(std::ranges::count_if(m_updates, [](const auto &u) { return u.kind != Update::HeldBack; }));
}

int UpdateModel::security() const
{
    return int(std::ranges::count(m_updates, Update::Security, &Update::kind));
}

QString UpdateModel::downloadSize() const
{
    qint64 total = 0;
    for (const auto &update : m_updates) {
        if (update.kind != Update::HeldBack)
            total += update.size;
    }
    return total > 0 ? QLocale().formattedDataSize(total, 1, QLocale::DataSizeSIFormat) : QString();
}

void UpdateModel::check(bool refresh)
{
    if (m_state == "checking"_L1 || m_state == "preparing"_L1 || m_state == "installing"_L1)
        return;
    m_error.clear();
    setState(u"checking"_s);
    m_source->check(refresh);
}

void UpdateModel::install()
{
    if (m_state != "available"_L1 || available() == 0)
        return;
    m_chosen.clear();
    for (const auto &update : std::as_const(m_updates)) {
        if (update.kind != Update::HeldBack)
            m_chosen.append(update.id);
    }
    setState(u"preparing"_s);
    m_source->prepare(m_chosen);
}

void UpdateModel::confirm()
{
    if (m_state == "confirm"_L1)
        startInstalling();
}

void UpdateModel::cancel()
{
    if (m_state == "confirm"_L1)
        setState(u"available"_s);
    else if (m_state == "preparing"_L1 || m_state == "installing"_L1)
        m_source->cancel();
}

void UpdateModel::startInstalling()
{
    setProgress({});
    setState(u"installing"_s);
    m_source->install(m_chosen);
}

void UpdateModel::setProgress(const Progress &progress)
{
    m_progress = progress;
    Q_EMIT progressChanged();
}

QString UpdateModel::step() const
{
    switch (m_progress.step) {
    case Progress::Starting:
        return u"starting"_s;
    case Progress::WaitingForPassword:
        return u"password"_s;
    case Progress::WaitingForOthers:
        return u"others"_s;
    case Progress::Downloading:
        return u"downloading"_s;
    case Progress::Installing:
        return u"installing"_s;
    }
    return {};
}

void UpdateModel::setState(const QString &state)
{
    m_state = state;
    Q_EMIT changed();
}

void UpdateModel::show(QList<Update> updates)
{
    std::ranges::sort(updates, [](const Update &a, const Update &b) {
        return a.kind != b.kind ? a.kind < b.kind : a.name.localeAwareCompare(b.name) < 0;
    });
    beginResetModel();
    m_updates = std::move(updates);
    endResetModel();
    setState(m_updates.isEmpty() ? u"current"_s : u"available"_s);
}

void UpdateModel::setSizes(const QHash<QString, qint64> &bytesById)
{
    if (m_updates.isEmpty())
        return;
    for (auto &update : m_updates)
        update.size = bytesById.value(update.id, update.size);
    Q_EMIT dataChanged(index(0), index(int(m_updates.size()) - 1), {SizeRole});
    Q_EMIT changed();
}

void UpdateModel::fail(const QString &state, const QString &details)
{
    beginResetModel();
    m_updates.clear();
    endResetModel();
    m_error = details;
    setState(state);
}
