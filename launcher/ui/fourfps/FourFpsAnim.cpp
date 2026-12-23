#include "FourFpsAnim.h"

#include <QApplication>
#include <QEasingCurve>
#include <QEvent>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QVariantAnimation>
#include <cmath>

namespace fps {
namespace {

// Capa transparente que vive encima del botón solo mientras dura la animación.
class ButtonFx : public QWidget {
   public:
    enum Kind { Shine, NavBar, Ripple };

    ButtonFx(QPushButton* button, Kind kind, QColor color, QPointF origin = {})
        : QWidget(button), m_kind(kind), m_color(std::move(color)), m_origin(origin)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
        setGeometry(button->rect());
        auto* a = new QVariantAnimation(this);
        a->setStartValue(0.0);
        a->setEndValue(1.0);
        a->setDuration(kind == Shine ? 420 : kind == Ripple ? 380 : 260);
        a->setEasingCurve(QEasingCurve::OutCubic);
        connect(a, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            m_t = v.toDouble();
            update();
        });
        connect(a, &QVariantAnimation::finished, this, &QObject::deleteLater);
        show();
        a->start();
    }

   protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QPainterPath clip;
        clip.addRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 7, 7);
        p.setClipPath(clip);
        QColor c = m_color;
        QColor clear = m_color;
        clear.setAlpha(0);
        if (m_kind == Shine) {
            // franja diagonal que cruza el botón una vez
            const double band = qMax(40.0, width() * 0.35);
            const double x = -band + (width() + band * 2) * m_t;
            QLinearGradient g(x - band / 2, 0, x + band / 2, height() * 0.6);
            g.setColorAt(0, clear);
            g.setColorAt(0.5, c);
            g.setColorAt(1, clear);
            p.fillRect(rect(), g);
        } else if (m_kind == Ripple) {
            c.setAlphaF(c.alphaF() * (1.0 - m_t));
            p.setPen(Qt::NoPen);
            p.setBrush(c);
            const double r = std::hypot(width(), height()) * m_t;
            p.drawEllipse(m_origin, r, r);
        } else {
            // barrita del menú: crece desde el centro y se desvanece
            c.setAlphaF(m_t < 0.6 ? 1.0 : (1.0 - m_t) / 0.4);
            const double h = height() * 0.6 * qMin(1.0, m_t * 1.6);
            p.fillRect(QRectF(1, (height() - h) / 2, 3, h), c);
        }
    }

   private:
    Kind m_kind;
    QColor m_color;
    QPointF m_origin;
    double m_t = 0;
};

class ButtonWatcher : public QObject {
   public:
    ButtonWatcher(QWidget* root, std::function<QColor()> accent) : QObject(root), m_root(root), m_accent(std::move(accent)) {}

    bool eventFilter(QObject* o, QEvent* e) override
    {
        const auto type = e->type();
        if (type != QEvent::Enter && type != QEvent::MouseButtonPress)
            return false;
        auto* b = qobject_cast<QPushButton*>(o);
        if (!b || !b->isEnabled() || !m_root->isAncestorOf(b))
            return false;
        const QString n = b->objectName();
        const bool nav = n == QLatin1String("navButton");
        const bool solid = n == QLatin1String("playButton") || n == QLatin1String("fpsCardPlay") || n == QLatin1String("fpsPrimary");
        if (!nav && !solid)
            return false;
        const QColor accent = m_accent();
        // sobre un botón claro el brillo tiene que ser oscuro para notarse
        const bool darkFx = solid && accent.lightness() > 190;
        if (type == QEvent::Enter) {
            if (nav && !b->isChecked())
                new ButtonFx(b, ButtonFx::NavBar, accent);
            else if (solid)
                new ButtonFx(b, ButtonFx::Shine, darkFx ? QColor(0, 0, 0, 45) : QColor(255, 255, 255, 110));
        } else {
            new ButtonFx(b, ButtonFx::Ripple, darkFx ? QColor(0, 0, 0, 60) : QColor(255, 255, 255, 90),
                         static_cast<QMouseEvent*>(e)->position());
        }
        return false;
    }

   private:
    QWidget* m_root;
    std::function<QColor()> m_accent;
};

}  // namespace

void installButtonAnimations(QWidget* root, std::function<QColor()> accent)
{
    qApp->installEventFilter(new ButtonWatcher(root, std::move(accent)));
}

void slideIn(QWidget* page)
{
    auto* host = page ? page->parentWidget() : nullptr;
    if (!host)
        return;
    const QPoint end = host->contentsRect().topLeft();
    auto* a = new QPropertyAnimation(page, "pos", page);
    a->setDuration(190);
    a->setEasingCurve(QEasingCurve::OutCubic);
    a->setStartValue(end + QPoint(0, 18));
    a->setEndValue(end);
    a->start(QAbstractAnimation::DeleteWhenStopped);
}

}  // namespace fps
