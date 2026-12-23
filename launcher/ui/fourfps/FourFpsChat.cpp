// 4fps - Chat del stream sobre el juego.
// El launcher se conecta al chat del canal (solo con el nombre) y pinta los mensajes en un
// overlay transparente, siempre encima, click-through. Misma técnica que el overlay de letras,
// así funciona en TODAS las versiones y loaders sin tocar el cliente.
//
// Twitch: IRC anónimo (justinfan), texto plano, solo el nombre del canal.
// Kick / YouTube: etapas siguientes (ver connectKick / connectYouTube).

#include "FourFpsFeatures.h"

#include <QApplication>
#include <QColor>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <QTcpSocket>
#include <QTimer>
#include <QRandomGenerator>
#include <deque>

namespace fps {

namespace {

constexpr int kMaxLines = 9;  // cuántos mensajes se ven a la vez

struct ChatMsg {
    QString user;
    QString text;
    QColor color;
};

// color estable a partir del nombre, cuando la plataforma no manda uno
QColor colorForName(const QString& name)
{
    static const QColor palette[] = { QColor(0xFF4F7B), QColor(0x5BC8FF), QColor(0x7BE05B), QColor(0xFFC247),
                                      QColor(0xC88CFF), QColor(0xFF8A47), QColor(0x47E0C8), QColor(0xFF6B6B) };
    uint h = 5381;
    for (QChar c : name)
        h = ((h << 5) + h) + c.unicode();
    return palette[h % (sizeof(palette) / sizeof(palette[0]))];
}

// ---------------------------------------------------------------- overlay transparente
class ChatOverlay : public QWidget {
   public:
    ChatOverlay() : QWidget(nullptr, Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool | Qt::WindowTransparentForInput)
    {
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_ShowWithoutActivating);
        place();
    }

    void add(const ChatMsg& m)
    {
        m_msgs.push_back(m);
        while ((int)m_msgs.size() > kMaxLines)
            m_msgs.pop_front();
        update();
    }

    void place()
    {
        const QString pos = setting(cfg::StreamChatPosition).toString();
        const int scale = setting(cfg::StreamChatSize).toInt();  // 0 chico, 1 mediano, 2 grande
        m_base = scale == 2 ? 20 : scale == 1 ? 16 : 13;
        resize(m_base * 26, (m_base + 6) * kMaxLines + 16);
        if (auto* sc = QGuiApplication::primaryScreen()) {
            const QRect g = sc->geometry();
            const bool left = pos.endsWith("izquierda");
            const int x = left ? g.left() + 12 : g.right() - width() - 12;
            const int y = pos.startsWith("abajo") ? g.bottom() - height() - 110 : g.top() + 12;
            move(x, y);
        }
    }

   protected:
    void paintEvent(QPaintEvent*) override
    {
        if (m_msgs.empty())
            return;
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QFont fu = font();
        fu.setPixelSize(m_base);
        fu.setBold(true);
        QFont fm = font();
        fm.setPixelSize(m_base);
        const int lineH = m_base + 6;
        const int pad = 8;
        const int n = (int)m_msgs.size();
        const int h = lineH * n + pad * 2;
        const int w = width();
        const QRectF card(0, height() - h, w, h);  // crece hacia arriba desde abajo
        QPainterPath path;
        path.addRoundedRect(card, 10, 10);
        p.fillPath(path, QColor(10, 10, 12, 165));
        int y = int(card.top()) + pad;
        QFontMetrics fmu(fu), fmm(fm);
        for (const auto& m : m_msgs) {
            int x = int(card.left()) + pad;
            const QString u = m.user + QStringLiteral(": ");
            p.setFont(fu);
            p.setPen(m.color.isValid() ? m.color : QColor(Qt::white));
            p.drawText(x, y, w - pad * 2, lineH, Qt::AlignLeft | Qt::AlignVCenter, u);
            x += fmu.horizontalAdvance(u);
            p.setFont(fm);
            p.setPen(QColor(235, 235, 240));
            const int tw = int(card.right()) - pad - x;
            p.drawText(x, y, tw, lineH, Qt::AlignLeft | Qt::AlignVCenter, fmm.elidedText(m.text, Qt::ElideRight, tw));
            y += lineH;
        }
    }

   private:
    std::deque<ChatMsg> m_msgs;
    int m_base = 16;
};

}  // namespace

// ================================================================= ChatService

ChatService* ChatService::get()
{
    static ChatService* s = new ChatService(qApp);
    return s;
}

ChatService::ChatService(QObject* parent) : QObject(parent) {}

void ChatService::reposition()
{
    if (auto* ov = static_cast<ChatOverlay*>(m_overlay)) {
        ov->place();
        ov->update();
    }
}

void ChatService::pushMessage(const QString& user, const QString& text, unsigned int color)
{
    if (!m_overlay || user.isEmpty() || text.isEmpty())
        return;
    ChatMsg m;
    m.user = user;
    m.text = text;
    m.color = color ? QColor::fromRgb(color) : colorForName(user);
    static_cast<ChatOverlay*>(m_overlay)->add(m);
}

void ChatService::teardownSource()
{
    if (m_twitch) {
        m_twitch->disconnect(this);
        m_twitch->abort();
        m_twitch->deleteLater();
        m_twitch = nullptr;
    }
    m_twitchBuf.clear();
}

void ChatService::start()
{
    if (m_running)
        return;
    m_platform = setting(cfg::StreamChatPlatform).toString().toLower();
    m_channel = setting(cfg::StreamChatName).toString().trimmed();
    m_channel.remove('@');
    if (m_channel.contains('/'))
        m_channel = m_channel.section('/', -1);
    if (m_channel.isEmpty())
        return;
    m_running = true;
    if (!m_overlay)
        m_overlay = new ChatOverlay();
    m_overlay->show();
    if (m_platform == "twitch")
        connectTwitch(m_channel);
    else if (m_platform == "kick")
        connectKick(m_channel);
    else if (m_platform == "youtube")
        connectYouTube(m_channel);
}

void ChatService::stop()
{
    m_running = false;
    teardownSource();
    if (m_overlay) {
        m_overlay->deleteLater();
        m_overlay = nullptr;
    }
}

void ChatService::restart()
{
    stop();
    if (streamMode() && enabled(cfg::StreamChat))
        start();  // relee los ajustes; solo arranca con Modo stream y el chat activados
}

// ---------------------------------------------------------------- Twitch (IRC anónimo)
void ChatService::connectTwitch(const QString& channel)
{
    teardownSource();
    m_twitch = new QTcpSocket(this);
    const QString chan = channel.toLower();

    connect(m_twitch, &QTcpSocket::connected, this, [this, chan] {
        const int rnd = QRandomGenerator::global()->bounded(10000, 99999);
        QByteArray hello;
        hello += "CAP REQ :twitch.tv/tags\r\n";
        hello += "NICK justinfan" + QByteArray::number(rnd) + "\r\n";
        hello += "JOIN #" + chan.toUtf8() + "\r\n";
        m_twitch->write(hello);
    });

    connect(m_twitch, &QTcpSocket::readyRead, this, [this] {
        m_twitchBuf += m_twitch->readAll();
        int nl;
        while ((nl = m_twitchBuf.indexOf('\n')) >= 0) {
            QByteArray raw = m_twitchBuf.left(nl);
            m_twitchBuf.remove(0, nl + 1);
            if (raw.endsWith('\r'))
                raw.chop(1);
            const QString line = QString::fromUtf8(raw);
            if (line.startsWith("PING")) {
                m_twitch->write("PONG" + raw.mid(4) + "\r\n");
                continue;
            }
            if (!line.contains(" PRIVMSG "))
                continue;

            QString tags;
            QString rest = line;
            if (rest.startsWith('@')) {
                const int sp = rest.indexOf(' ');
                tags = rest.mid(1, sp - 1);
                rest = rest.mid(sp + 1);
            }
            const int bang = rest.indexOf('!');
            QString user = (rest.startsWith(':') && bang > 1) ? rest.mid(1, bang - 1) : QString();
            const int msgSep = rest.indexOf(" :");
            const QString text = msgSep >= 0 ? rest.mid(msgSep + 2) : QString();

            unsigned int color = 0;
            if (!tags.isEmpty()) {
                const QStringList parts = tags.split(';');
                for (const QString& kv : parts) {
                    const int eq = kv.indexOf('=');
                    if (eq < 0)
                        continue;
                    const QString k = kv.left(eq), v = kv.mid(eq + 1);
                    if (k == "display-name" && !v.isEmpty())
                        user = v;
                    else if (k == "color" && v.startsWith('#'))
                        color = 0xFF000000u | v.mid(1).toUInt(nullptr, 16);
                }
            }
            pushMessage(user, text, color);
        }
    });

    connect(m_twitch, &QTcpSocket::disconnected, this, [this, chan] {
        if (m_running && m_platform == "twitch")
            QTimer::singleShot(5000, this, [this, chan] {
                if (m_running && m_platform == "twitch")
                    connectTwitch(chan);
            });
    });

    m_twitch->connectToHost(QStringLiteral("irc.chat.twitch.tv"), 6667);
}

// ---------------------------------------------------------------- Kick (etapa siguiente)
void ChatService::connectKick(const QString& /*channel*/)
{
    // Kick manda el chat por websocket (Pusher). Necesita el módulo Qt WebSockets (pendiente). Etapa 2.
}

// ---------------------------------------------------------------- YouTube (etapa siguiente)
void ChatService::connectYouTube(const QString& /*channel*/)
{
    // YouTube no da acceso anónimo directo al chat en vivo con solo el nombre. Etapa 3.
}

}  // namespace fps
