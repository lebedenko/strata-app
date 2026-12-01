#pragma once

#include <QAbstractListModel>
#include <QJsonObject>
#include <QVariantMap>
#include <QVector>

#include "dbus/strata_dbus_client.hpp"
#include "decoder/keycode_decoder.hpp"

namespace strata::model {

struct KeyItem {
    int position{0};
    QString behavior;
    QString primaryLabel;
    QString secondaryLabel;
    QString tooltip;
    QString category;
    bool isLayerTrigger{false};
    uint32_t param1{0};
    uint32_t param2{0};
};

struct SensorItem {
    int sensorIndex{0};
    QString behavior;
    QString cwLabel;
    QString ccwLabel;
    QString tooltip;
    QString category;
};

class KeymapModel : public QAbstractListModel {
    Q_OBJECT

    Q_PROPERTY(int currentLayer READ currentLayer WRITE setCurrentLayer NOTIFY currentLayerChanged)
    Q_PROPERTY(int totalKeys READ totalKeys NOTIFY totalKeysChanged)
    Q_PROPERTY(bool isLoading READ isLoading NOTIFY isLoadingChanged)
    Q_PROPERTY(quint64 revision READ revision NOTIFY revisionChanged)
    Q_PROPERTY(QString layoutId READ layoutId WRITE setLayoutId NOTIFY layoutIdChanged)
    Q_PROPERTY(QVariantMap layoutData READ layoutData NOTIFY layoutDataChanged)

public:
    enum KeyRoles {
        PositionRole = Qt::UserRole + 1,
        BehaviorRole,
        PrimaryLabelRole,
        SecondaryLabelRole,
        TooltipRole,
        CategoryRole,
        IsLayerTriggerRole,
        Param1Role,
        Param2Role,
    };

    explicit KeymapModel(dbus::StrataDBusClient *client, QObject *parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index,
                                int role = Qt::DisplayRole) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] int currentLayer() const noexcept { return currentLayer_; }
    void setCurrentLayer(int layer);

    [[nodiscard]] int totalKeys() const noexcept { return static_cast<int>(keys_.size()); }
    [[nodiscard]] bool isLoading() const noexcept { return isLoading_; }
    [[nodiscard]] quint64 revision() const noexcept { return revision_; }

    [[nodiscard]] const QString &layoutId() const noexcept { return layoutId_; }
    void setLayoutId(const QString &id);

    [[nodiscard]] const QVariantMap &layoutData() const noexcept { return layoutData_; }

    Q_INVOKABLE [[nodiscard]] QVariantMap getKeyData(int position) const;
    Q_INVOKABLE [[nodiscard]] QVariantMap getSensorData(int sensorIndex, int pressPos = -1) const;
    Q_INVOKABLE void reload();
    Q_INVOKABLE bool loadLayout(const QString &layoutId);

signals:
    void currentLayerChanged();
    void totalKeysChanged();
    void isLoadingChanged();
    void sensorDataChanged();
    void revisionChanged();
    void layoutIdChanged();
    void layoutDataChanged();

private slots:
    void onLayerBindingsLoaded(int layer, int count);
    void onKeymapLoaded(const QString &buildId, const QString &source, uint layerCount);
    void onDeviceStateChanged();

private:
    void populateKeys(int layer);
    void updateLayoutFromDevice();

    dbus::StrataDBusClient *client_{nullptr};
    int currentLayer_{0};
    bool isLoading_{false};
    quint64 revision_{0};
    QString layoutId_;
    QJsonObject layoutJson_;
    QVariantMap layoutData_;
    QVector<KeyItem> keys_;
    QVector<SensorItem> sensors_;
};

} // namespace strata::model
