// 4fps Event Client - edicion recortada para eventos (misma base Prism, GPL-3.0)
#include "FourFpsEventShell.h"
#include "FourFpsShell.h"     // fps::makeButton / makeLabel / makeCard / repolish
#include "FourFpsFeatures.h"  // fps::confirmLaunch

#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QRegularExpression>
#include <QSize>
#include <QVBoxLayout>

#include "Application.h"
#include "InstanceList.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/auth/AccountList.h"
#include "minecraft/auth/MinecraftAccount.h"
#include "minecraft/launch/MinecraftTarget.h"
#include "ui/dialogs/MSALoginDialog.h"

// Recorta una imagen cuadrada a un circulo del tamano dado (para el riel de eventos).
static QPixmap circlePixmap(const QPixmap& src, int size)
{
    QPixmap out(size, size);
    out.fill(Qt::transparent);
    if (src.isNull())
        return out;
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    QPainterPath clip;
    clip.addEllipse(0, 0, size, size);
    p.setClipPath(clip);
    QPixmap scaled = src.scaled(size, size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    p.drawPixmap((size - scaled.width()) / 2, (size - scaled.height()) / 2, scaled);
    return out;
}

FourFpsEventShell::FourFpsEventShell(std::function<void()> onSettings, QWidget* parent)
    : QWidget(parent), m_onSettings(std::move(onSettings))
{
    setObjectName(QStringLiteral("fpsEventShell"));
    loadEvents();

    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(0);
    row->addWidget(buildRail());
    row->addWidget(buildStage(), 1);

    if (!m_events.isEmpty())
        selectEvent(0);
    refreshAccountButton();

    auto* accounts = APPLICATION->accounts();
    connect(accounts, &AccountList::listChanged, this, &FourFpsEventShell::refreshAccountButton);
    connect(accounts, &AccountList::defaultAccountChanged, this, &FourFpsEventShell::refreshAccountButton);
}

QString FourFpsEventShell::eventsConfigPath()
{
    // El instalador puede dejar un eventos.json junto a los datos del launcher para anadir/editar eventos.
    return QDir(APPLICATION->dataRoot()).filePath(QStringLiteral("eventclient/eventos.json"));
}

void FourFpsEventShell::loadEvents()
{
    // Evento por defecto embebido (Panakistan 2). Los assets viajan dentro del .exe.
    EventDef def;
    def.id = QStringLiteral("panakistan2");
    def.name = QStringLiteral("Panakistan 2");
    def.titleImage = QStringLiteral(":/eventclient/title_panakistan2.png");
    def.iconImage = QStringLiteral(":/eventclient/icon_panakistan2.png");
    def.mcVersion = QStringLiteral("1.20.1");
    def.loader = QStringLiteral("forge");
    def.server = QStringLiteral("permaquistan.serverprism.online");
    def.instanceName = QStringLiteral("Panakistan 2");
    m_events.append(def);

    // eventos.json opcional: permite agregar mas eventos sin recompilar.
    QFile f(eventsConfigPath());
    if (f.open(QIODevice::ReadOnly)) {
        const auto doc = QJsonDocument::fromJson(f.readAll());
        const auto arr = doc.object().value(QStringLiteral("events")).toArray();
        for (const auto& v : arr) {
            const auto o = v.toObject();
            if (o.value(QStringLiteral("id")).toString().isEmpty())
                continue;
            EventDef e;
            e.id = o.value(QStringLiteral("id")).toString();
            e.name = o.value(QStringLiteral("name")).toString(e.id);
            e.titleImage = o.value(QStringLiteral("titleImage")).toString();
            e.iconImage = o.value(QStringLiteral("iconImage")).toString();
            e.mcVersion = o.value(QStringLiteral("mcVersion")).toString();
            e.loader = o.value(QStringLiteral("loader")).toString();
            e.server = o.value(QStringLiteral("server")).toString();
            e.instanceName = o.value(QStringLiteral("instanceName")).toString(e.name);
            // si ya existe un evento con ese id, lo reemplaza
            bool replaced = false;
            for (auto& existing : m_events)
                if (existing.id == e.id) {
                    existing = e;
                    replaced = true;
                    break;
                }
            if (!replaced)
                m_events.append(e);
        }
    }
}

QWidget* FourFpsEventShell::buildRail()
{
    auto* rail = new QWidget(this);
    rail->setObjectName(QStringLiteral("fpsEventRail"));
    rail->setFixedWidth(78);
    auto* v = new QVBoxLayout(rail);
    v->setContentsMargins(0, 14, 0, 14);
    v->setSpacing(14);
    v->setAlignment(Qt::AlignHCenter);

    // logo 4FPS (mismo recurso que usa el launcher normal)
    auto* logo = new QLabel(rail);
    logo->setAlignment(Qt::AlignCenter);
    logo->setPixmap(QIcon(QStringLiteral(":/org.prismlauncher.PrismLauncher.logo.svg")).pixmap(QSize(58, 24)));
    v->addWidget(logo, 0, Qt::AlignHCenter);

    // circulos de evento
    auto* eventsHost = new QWidget(rail);
    m_railEvents = new QVBoxLayout(eventsHost);
    m_railEvents->setContentsMargins(0, 6, 0, 0);
    m_railEvents->setSpacing(14);
    m_railEvents->setAlignment(Qt::AlignHCenter);
    for (int i = 0; i < m_events.size(); i++) {
        const auto& ev = m_events[i];
        auto* btn = new QPushButton(eventsHost);
        btn->setObjectName(QStringLiteral("fpsEventCircle"));
        btn->setCheckable(true);
        btn->setFixedSize(50, 50);
        btn->setToolTip(ev.name);
        QPixmap icon(ev.iconImage);
        if (!icon.isNull()) {
            btn->setIcon(QIcon(circlePixmap(icon, 46)));
            btn->setIconSize(QSize(46, 46));
        } else {
            btn->setText(ev.name.left(2).toUpper());
        }
        connect(btn, &QPushButton::clicked, this, [this, i] { selectEvent(i); });
        m_eventButtons.append(btn);
        m_railEvents->addWidget(btn, 0, Qt::AlignHCenter);
    }
    v->addWidget(eventsHost, 0, Qt::AlignHCenter);

    v->addStretch(1);

    // separador + cuenta del usuario
    auto* sep = new QFrame(rail);
    sep->setObjectName(QStringLiteral("fpsEventRailSep"));
    sep->setFixedSize(44, 1);
    v->addWidget(sep, 0, Qt::AlignHCenter);

    m_accountBtn = new QPushButton(rail);
    m_accountBtn->setObjectName(QStringLiteral("fpsEventAccount"));
    m_accountBtn->setFixedSize(50, 50);
    m_accountBtn->setToolTip(tr("Cuenta"));
    m_accountBtn->setIcon(QIcon::fromTheme(QStringLiteral("accounts")));
    m_accountBtn->setIconSize(QSize(24, 24));
    connect(m_accountBtn, &QPushButton::clicked, this, &FourFpsEventShell::showAccountPanel);
    v->addWidget(m_accountBtn, 0, Qt::AlignHCenter);

    return rail;
}

QWidget* FourFpsEventShell::buildStage()
{
    auto* stage = new QWidget(this);
    stage->setObjectName(QStringLiteral("fpsEventStage"));
    auto* v = new QVBoxLayout(stage);
    v->setContentsMargins(28, 18, 28, 28);
    v->setSpacing(0);

    // barra superior: ajustes a la derecha
    auto* top = new QHBoxLayout();
    top->addStretch(1);
    auto* gear = new QPushButton(stage);
    gear->setObjectName(QStringLiteral("fpsEventGear"));
    gear->setCursor(Qt::PointingHandCursor);
    gear->setIcon(QIcon::fromTheme(QStringLiteral("settings")));
    gear->setIconSize(QSize(22, 22));
    gear->setFixedSize(40, 40);
    gear->setToolTip(tr("Ajustes"));
    connect(gear, &QPushButton::clicked, this, [this] {
        if (m_onSettings)
            m_onSettings();
    });
    top->addWidget(gear, 0, Qt::AlignTop);
    v->addLayout(top);

    v->addStretch(2);

    // tarjeta con el titulo del evento
    auto* titleCard = fps::makeCard(stage, QStringLiteral("fpsEventTitleCard"));
    auto* tv = new QVBoxLayout(titleCard);
    tv->setContentsMargins(28, 26, 28, 26);
    tv->setSpacing(6);
    m_titleImg = new QLabel(titleCard);
    m_titleImg->setAlignment(Qt::AlignCenter);
    m_titleImg->setMinimumHeight(120);
    tv->addWidget(m_titleImg);
    m_titleText = fps::makeLabel(QString(), QStringLiteral("fpsEventTitleText"), titleCard);
    m_titleText->setAlignment(Qt::AlignCenter);
    m_titleText->setVisible(false);
    tv->addWidget(m_titleText);
    v->addWidget(titleCard, 0, Qt::AlignHCenter);

    v->addStretch(1);

    // boton JUGAR grande (gris/blanco)
    m_play = new QPushButton(tr("JUGAR"), stage);
    m_play->setObjectName(QStringLiteral("fpsEventPlay"));
    m_play->setCursor(Qt::PointingHandCursor);
    m_play->setMinimumSize(360, 72);
    m_play->setMaximumWidth(520);
    connect(m_play, &QPushButton::clicked, this, &FourFpsEventShell::playSelected);
    v->addWidget(m_play, 0, Qt::AlignHCenter);

    m_playHint = fps::makeLabel(QString(), QStringLiteral("fpsEventHint"), stage);
    m_playHint->setAlignment(Qt::AlignCenter);
    v->addWidget(m_playHint, 0, Qt::AlignHCenter);

    v->addStretch(2);
    return stage;
}

void FourFpsEventShell::selectEvent(int index)
{
    if (index < 0 || index >= m_events.size())
        return;
    m_current = index;
    for (int i = 0; i < m_eventButtons.size(); i++)
        m_eventButtons[i]->setChecked(i == index);

    const auto& ev = m_events[index];
    QPixmap title(ev.titleImage);
    if (!title.isNull()) {
        m_titleImg->setVisible(true);
        m_titleText->setVisible(false);
        m_titleImg->setPixmap(title.scaled(560, 180, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        m_titleImg->setVisible(false);
        m_titleText->setVisible(true);
        m_titleText->setText(ev.name);
    }
    if (m_playHint)
        m_playHint->setText(tr("Minecraft %1 · %2").arg(ev.mcVersion, ev.server));
}

MinecraftInstance* FourFpsEventShell::instanceForEvent(const EventDef& ev)
{
    auto* list = APPLICATION->instances();
    for (int i = 0; i < list->count(); i++) {
        auto* inst = list->at(i);
        if (!inst)
            continue;
        if (inst->name().compare(ev.instanceName, Qt::CaseInsensitive) == 0 || inst->id() == ev.id)
            return inst;
    }
    return nullptr;
}

void FourFpsEventShell::playSelected()
{
    if (m_current < 0 || m_current >= m_events.size())
        return;
    const auto& ev = m_events[m_current];

    auto* accounts = APPLICATION->accounts();
    if (!accounts->anyAccountIsValid()) {
        QMessageBox::information(this, tr("Inicia sesión"),
                                 tr("Primero inicia sesión con tu cuenta (premium o no premium) para entrar al evento."));
        showAccountPanel();
        return;
    }

    auto* inst = instanceForEvent(ev);
    if (!inst) {
        QMessageBox::warning(this, tr("Falta la instancia del evento"),
                             tr("No encontré la instancia \"%1\" con los mods del evento. "
                                "Reinstala el Event Client para que quede lista.")
                                 .arg(ev.instanceName));
        return;
    }
    if (inst->isRunning())
        return;
    if (!fps::confirmLaunch(this, inst))
        return;

    APPLICATION->launch(inst, LaunchMode::Normal,
                        std::make_shared<MinecraftTarget>(MinecraftTarget::parse(ev.server, false)));
}

void FourFpsEventShell::showAccountPanel()
{
    QDialog dlg(this);
    dlg.setObjectName(QStringLiteral("fpsEventAccountDialog"));
    dlg.setWindowTitle(tr("Cuenta"));
    auto* v = new QVBoxLayout(&dlg);
    v->setContentsMargins(24, 22, 24, 22);
    v->setSpacing(10);

    v->addWidget(fps::makeLabel(tr("Premium"), QStringLiteral("fpsSectionTitle"), &dlg));
    auto* info = fps::makeLabel(tr("Se abre la ventana de Microsoft en tu navegador. Tu contraseña nunca pasa por el launcher."),
                                QStringLiteral("fpsMuted"), &dlg);
    info->setWordWrap(true);
    v->addWidget(info);
    auto* ms = fps::makeButton(tr("Iniciar sesión con Microsoft"), QStringLiteral("accounts"), true, &dlg);
    ms->setMinimumHeight(44);
    connect(ms, &QPushButton::clicked, &dlg, [this, &dlg] {
        auto account = MSALoginDialog::newAccount(&dlg);
        if (account) {
            auto accounts = APPLICATION->accounts();
            accounts->addAccount(account);
            if (accounts->count() == 1)
                accounts->setDefaultAccount(account);
            refreshAccountButton();
        }
    });
    v->addWidget(ms);

    auto* sep = new QFrame(&dlg);
    sep->setObjectName(QStringLiteral("fpsSeparator"));
    sep->setFixedHeight(1);
    v->addSpacing(6);
    v->addWidget(sep);
    v->addSpacing(6);

    v->addWidget(fps::makeLabel(tr("No premium (offline)"), QStringLiteral("fpsSectionTitle"), &dlg));
    auto* name = new QLineEdit(&dlg);
    name->setObjectName(QStringLiteral("fpsInput"));
    name->setPlaceholderText(tr("Tu nombre"));
    name->setMaxLength(16);
    v->addWidget(name);
    v->addWidget(fps::makeLabel(tr("3 a 16 caracteres: letras, números y guion bajo."), QStringLiteral("fpsHint"), &dlg));
    auto* addOff = fps::makeButton(QStringLiteral("+  ") + tr("Añadir cuenta offline"), QString(), false, &dlg);
    addOff->setMinimumHeight(40);
    connect(addOff, &QPushButton::clicked, &dlg, [this, name] {
        auto accounts = APPLICATION->accounts();
        if (!accounts->anyAccountIsValid()) {
            QMessageBox::warning(this, tr("Cuenta premium necesaria"),
                                 tr("Para usar cuentas offline primero tienes que iniciar sesión una vez con una cuenta de Microsoft que tenga Minecraft."));
            return;
        }
        const QString n = name->text().trimmed();
        if (!QRegularExpression(QStringLiteral("^[A-Za-z0-9_]{3,16}$")).match(n).hasMatch()) {
            QMessageBox::warning(this, tr("Nombre no válido"), tr("Usa de 3 a 16 caracteres: letras, números y guion bajo."));
            return;
        }
        if (auto account = MinecraftAccount::createOffline(n)) {
            account->login()->start();
            accounts->addAccount(account);
            if (accounts->count() == 1)
                accounts->setDefaultAccount(account);
            name->clear();
            refreshAccountButton();
        }
    });
    v->addWidget(addOff);

    auto* close = fps::makeButton(tr("Listo"), QString(), false, &dlg);
    connect(close, &QPushButton::clicked, &dlg, &QDialog::accept);
    v->addSpacing(6);
    v->addWidget(close);

    dlg.exec();
    refreshAccountButton();
}

void FourFpsEventShell::refreshAccountButton()
{
    if (!m_accountBtn)
        return;
    auto* accounts = APPLICATION->accounts();
    auto def = accounts->defaultAccount();
    if (def)
        m_accountBtn->setToolTip(def->profileName().isEmpty() ? tr("Cuenta") : def->profileName());
    else
        m_accountBtn->setToolTip(tr("Iniciar sesión"));
}
