// 4fps Event Client - edicion recortada para eventos (misma base Prism, GPL-3.0)
#pragma once

#include <QList>
#include <QString>
#include <QWidget>
#include <functional>

class QStackedWidget;
class QLabel;
class QPushButton;
class QVBoxLayout;
class MinecraftInstance;

// Definicion de un evento: lo que se ve y a donde conecta.
struct EventDef {
    QString id;            // identificador interno (slug)
    QString name;          // nombre visible, ej "Panakistan 2"
    QString titleImage;    // ruta a imagen del titulo (logo ancho), vacio = usar texto
    QString iconImage;     // ruta al icono del evento (circulo del riel)
    QString mcVersion;     // ej "1.20.1"
    QString loader;        // ej "forge"
    QString server;        // ej "permaquistan.serverprism.online"
    QString instanceName;  // nombre de la instancia a lanzar (mods ya incluidos)
};

class FourFpsEventShell : public QWidget {
    Q_OBJECT
   public:
    explicit FourFpsEventShell(std::function<void()> onSettings, QWidget* parent = nullptr);

   public slots:
    void selectEvent(int index);
    void playSelected();
    void showAccountPanel();
    void refreshAccountButton();

   private:
    QWidget* buildRail();
    QWidget* buildStage();
    void loadEvents();
    MinecraftInstance* instanceForEvent(const EventDef& ev);
    static QString eventsConfigPath();

    std::function<void()> m_onSettings;
    QList<EventDef> m_events;
    int m_current = -1;

    QVBoxLayout* m_railEvents = nullptr;
    QList<QPushButton*> m_eventButtons;
    QPushButton* m_accountBtn = nullptr;

    QLabel* m_titleImg = nullptr;
    QLabel* m_titleText = nullptr;
    QPushButton* m_play = nullptr;
    QLabel* m_playHint = nullptr;
};
