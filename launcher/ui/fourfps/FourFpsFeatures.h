// 4fps - funciones extra: ajustes, conflictos de mods, crashes, servidores en vivo, galería,
// modo stream, modo PC lento, Discord Rich Presence y letras de canciones.
#pragma once

#include <QDateTime>
#include <QColor>
#include <QImage>
#include <QObject>
#include <QPixmap>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QWidget>
#include <functional>

#include "ui/pages/BasePage.h"

class MinecraftInstance;
class BaseInstance;
class QLocalSocket;
class QTcpServer;
class QTcpSocket;
class QProcess;
class QTimer;
class QLabel;
class QCheckBox;
class QPlainTextEdit;
class QLineEdit;
class QSpinBox;
class QComboBox;

namespace fps {

// versión de 4fps (se compara con la última release de GitHub)
// La versión real viene de BuildConfig.printableVersionString() (sincronizada con CMake).
// No hardcodear aquí: antes quedaba clavada y el aviso de actualización se confundía.

// ---------------------------------------------------------------- ajustes
namespace cfg {
inline const char* ConflictCheck = "FourFps_ConflictCheck";
inline const char* CrashExplainer = "FourFps_CrashExplainer";
inline const char* ModGroups = "FourFps_ModGroups";
inline const char* LiveServers = "FourFps_LiveServers";
inline const char* LiveServerList = "FourFps_LiveServerList";
inline const char* Events = "FourFps_Events";
inline const char* EventsUrl = "FourFps_EventsUrl";
inline const char* Gallery = "FourFps_Gallery";
inline const char* StreamMode = "FourFps_StreamMode";
inline const char* SlowPc = "FourFps_SlowPc";
inline const char* DiscordRpc = "FourFps_DiscordRpc";
inline const char* DiscordAppId = "FourFps_DiscordAppId";
inline const char* Lyrics = "FourFps_Lyrics";
inline const char* LyricsOffset = "FourFps_LyricsOffset";
inline const char* LyricsOverlay = "FourFps_LyricsOverlay";
inline const char* LyricsPort = "FourFps_LyricsPort";
inline const char* Accent = "FourFps_Accent";
inline const char* LyricsPosition = "FourFps_LyricsPosition";
inline const char* LyricsSize = "FourFps_LyricsSize";
inline const char* BgImage = "FourFps_BgImage";
inline const char* BgDim = "FourFps_BgDim";
inline const char* LaunchSound = "FourFps_PlaySound";  // WAV custom al darle a Jugar
// Chat del stream sobre el juego (modo stream)
inline const char* StreamChat = "FourFps_StreamChat";              // on/off
inline const char* StreamChatPlatform = "FourFps_StreamChatPlat";  // twitch / kick / youtube
inline const char* StreamChatName = "FourFps_StreamChatName";      // nombre del canal
inline const char* StreamChatPosition = "FourFps_StreamChatPos";   // esquina
inline const char* StreamChatSize = "FourFps_StreamChatSize";      // 0 chico / 1 mediano / 2 grande
inline const char* UpdateUrl = "FourFps_UpdateUrl";
inline const char* SeasonalBg = "FourFps_SeasonalBg";
inline const char* SeasonOverride = "FourFps_SeasonOverride";
inline const char* SeasonUrl = "FourFps_SeasonUrl";
inline const char* RewardsUrl = "FourFps_RewardsUrl";
inline const char* LiteMode = "FourFps_LiteMode";
}  // namespace cfg

void registerSettings();
bool enabled(const char* key);
QVariant setting(const char* key);
void setSetting(const char* key, const QVariant& v);

// Notifica cambios de ajustes 4fps (modo stream, servidores...) a quien esté escuchando
class Bus : public QObject {
    Q_OBJECT
   public:
    static Bus* get();
   signals:
    void settingsChanged();
    void backgroundChanged();  // solo el fondo (más liviano que settingsChanged)
};
// guarda un ajuste sin refrescar todo el launcher (para sliders que se mueven mucho)
void setSettingQuiet(const char* key, const QVariant& v);
// tema de fondo de temporada activo ahora ("normal", "halloween", "navidad", "anonuevo", "verano", "fiestaspatrias", "evento")
QString currentSeason();

// texto que se oculta en modo stream
QString streamSafe(const QString& text, const QString& replacement = QStringLiteral("••••••"));
bool streamMode();

// página "4fps" en Ajustes
class SettingsPage : public QWidget, public BasePage {
    Q_OBJECT
   public:
    explicit SettingsPage(QWidget* parent = nullptr);
    QString displayName() const override { return tr("Funciones 4fps"); }
    QIcon icon() const override;
    QString id() const override { return "fourfps-features"; }
    QString helpPage() const override { return QString(); }
    bool apply() override;

   private:
    QList<QPair<const char*, QCheckBox*>> m_checks;
    QPlainTextEdit* m_servers = nullptr;
    QLineEdit* m_discordId = nullptr;
    QLineEdit* m_eventsUrl = nullptr;
    QSpinBox* m_offset = nullptr;
    QComboBox* m_lyricsPos = nullptr;
    QComboBox* m_lyricsSize = nullptr;
    QComboBox* m_season = nullptr;
    // chat del stream (panel que aparece al activar Modo stream)
    QWidget* m_chatPanel = nullptr;
    QCheckBox* m_chatOn = nullptr;
    QComboBox* m_chatPlatform = nullptr;
    QLineEdit* m_chatName = nullptr;
    QComboBox* m_chatPos = nullptr;
    QComboBox* m_chatSize = nullptr;
};

// ---------------------------------------------------------------- ping de servidores (Server List Ping)
struct PingResult {
    bool online = false;
    QPixmap icon;
    int players = -1, maxPlayers = -1, pingMs = -1;
    QString version, motd;
    QString playersText() const;
};
void pingServer(QObject* ctx, const QString& address, std::function<void(PingResult)> done);

// ---------------------------------------------------------------- detector de conflictos
struct ConflictIssue {
    QString title;    // qué pasa
    QString detail;   // por qué
    QString fix;      // qué hacer
    QStringList mods; // archivos involucrados
};
QList<ConflictIssue> scanModConflicts(MinecraftInstance* inst);
// muestra el aviso si hay conflictos; devuelve true si se puede lanzar
bool confirmLaunch(QWidget* parent, MinecraftInstance* inst);

// ---------------------------------------------------------------- explicador de crashes
struct CrashExplanation {
    bool found = false;
    QString title, cause, fix;
    QString culpritModId, culpritFile;
    QString reportPath, rawExcerpt;
};
CrashExplanation explainCrash(MinecraftInstance* inst, const QDateTime& since);
void showCrashDialog(QWidget* parent, MinecraftInstance* inst, const CrashExplanation& e);

// ---------------------------------------------------------------- hardware y modo PC lento
struct Hardware {
    QString cpu, gpu;
    qint64 ramMb = 0;
    int cores = 0;
    bool weak() const;
};
Hardware detectHardware();
// modo ligero: PCs con 8 GB de RAM o menos (si el ajuste "Ajustar a mi PC" está activo)
bool liteMode();

// premios: cosméticos que se desbloquean con medallas (lista en premios.json del GitHub)
struct Reward {
    QString id, name, type, file, url, medal, desc;
    int medals = 0;
};
QList<Reward> rewards();
QString rewardPath(const Reward& r);  // vacío si la imagen todavía no está
bool rewardUnlocked(const Reward& r, const QStringList& owned);
QString rewardRequirement(const Reward& r);  // "Medalla Equipo 4fps" / "3 medallas"
QPixmap lockedThumb(const QPixmap& pm);
QString liteReason();

// RAM automática por instancia (ajuste de instancia "FourFpsAutoRam", activado por defecto)
struct AutoRam {
    int maxMb = 0, minMb = 0;
    QString reason;
};
bool autoRamEnabled(MinecraftInstance* inst);
void setAutoRamEnabled(MinecraftInstance* inst, bool on);
AutoRam computeAutoRam(MinecraftInstance* inst);
// aplica la RAM automática si está activa; devuelve el motivo (vacío si no se aplicó)
QString applyAutoRam(MinecraftInstance* inst);
bool slowModeActive(MinecraftInstance* inst);
// mods que pueden no correr bien en PCs débiles: devuelve el motivo o vacío
QString heavyModReason(const QString& nameOrFile);
// antes de instalar: avisa si alguno es pesado para este PC. true = seguir
bool confirmHeavyMods(QWidget* parent, MinecraftInstance* inst, const QStringList& names);
QString enableSlowMode(MinecraftInstance* inst);   // devuelve resumen de cambios
QString disableSlowMode(MinecraftInstance* inst);

// ---------------------------------------------------------------- grupos de mods
struct ModGroup {
    QString name;
    QStringList members;  // ids o nombres de archivo base
    bool locked = false;
};
QList<ModGroup> modGroups(MinecraftInstance* inst);
void saveModGroups(MinecraftInstance* inst, const QList<ModGroup>& groups);
QString modKey(const QString& fileName);  // "sodium-fabric-0.6.jar" -> "sodium"

// ---------------------------------------------------------------- Discord Rich Presence
class DiscordPresence : public QObject {
    Q_OBJECT
   public:
    static DiscordPresence* get();
    void setPlaying(const QString& details, const QString& state, const QDateTime& start);
    void setIdle();
    void clear();

   private:
    explicit DiscordPresence(QObject* parent = nullptr);
    void ensureConnected();
    void send(int op, const QByteArray& json);
    void pushActivity();
    QLocalSocket* m_sock = nullptr;
    bool m_ready = false;
    int m_pipe = 0;
    QString m_details, m_state;
    QDateTime m_start;
    bool m_hasActivity = false;
    QTimer* m_retry = nullptr;
};

// ---------------------------------------------------------------- letras de canciones
class LyricsService : public QObject {
    Q_OBJECT
   public:
    static LyricsService* get();
    void start();
    void stop();
    bool running() const { return m_running; }
    QString overlayUrl() const;
    void control(const QString& action);  // playpause / next / previous

   signals:
    void updated();

   public:
    QString title, artist, album, status, currentLine, nextLine;
    QImage cover;
    double positionMs = 0, durationMs = 0;
    bool synced = false, playing = false, searching = false;

   private:
    explicit LyricsService(QObject* parent = nullptr);
    void onHelperLine(const QByteArray& line);
    void fetchLyrics();
    void tryLyrics(QList<QUrl> tries, const QString& key, const QString& cacheFile);
    void tick();
    QByteArray stateJson() const;
    void handleHttp(QTcpSocket* s);
    QString helperScript() const;

    bool m_running = false;
    QProcess* m_helper = nullptr;
    QTcpServer* m_server = nullptr;
    QList<QPointer<QTcpSocket>> m_streams;  // clientes de juego (JSON por línea)
    QTimer* m_tick = nullptr;
    QList<QPair<double, QString>> m_lines;
    QString m_trackKey;
    qint64 m_lastReportWall = 0;
    double m_lastReportPos = 0;
    QByteArray m_buf;
    QWidget* m_overlay = nullptr;
};

// Chat del stream pintado sobre el juego (overlay transparente del launcher). Solo con el nombre del canal.
// Twitch: IRC anónimo. Kick/YouTube: etapas siguientes.
class ChatService : public QObject {
    Q_OBJECT
   public:
    static ChatService* get();
    void start();
    void stop();
    void restart();  // relee plataforma/canal de los ajustes y reconecta; arranca solo si StreamChat está ON
    bool running() const { return m_running; }
    void reposition();  // recoloca el overlay según los ajustes

   private:
    explicit ChatService(QObject* parent = nullptr);
    void connectTwitch(const QString& channel);
    void connectKick(const QString& channel);
    void connectYouTube(const QString& channel);
    void pushMessage(const QString& user, const QString& text, unsigned int color);
    void teardownSource();

    bool m_running = false;
    QTcpSocket* m_twitch = nullptr;
    QByteArray m_twitchBuf;
    QString m_channel, m_platform;
    QWidget* m_overlay = nullptr;
};

// ---------------------------------------------------------------- páginas / widgets
QWidget* buildGalleryPage(QWidget* parent);
void refreshGalleryPage(QWidget* page);
QWidget* buildLiveServersStrip(QWidget* parent);
QWidget* buildEventCard(QWidget* parent);
// color de la interfaz (botones, selección, bordes). El fondo sigue negro.
void applyAccent(const QColor& preview = QColor());
void openAccentPicker(QWidget* parent);
// Reproduce el sonido custom que el usuario puso para el botón de Jugar (si hay uno). WAV.
void playLaunchSound();
// panel central con imagen de fondo opcional (el menú y la barra de abajo no cambian)
QWidget* buildBackgroundHost(QWidget* parent, QWidget* content);
// aviso de versión nueva (consulta la última release de GitHub)
QWidget* buildUpdateBanner(QWidget* parent);
void editModGroups(QWidget* parent, MinecraftInstance* inst);
// antes de actualizar mods: filtra según grupos (devuelve nombres de archivo a actualizar)
QStringList applyGroupsToUpdate(QWidget* parent, MinecraftInstance* inst, const QStringList& wantUpdate, const QStringList& canUpdate);

}  // namespace fps
