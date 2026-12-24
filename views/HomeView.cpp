#include "HomeView.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QRadialGradient>
#include <QVBoxLayout>

#include "Theme.h"
#include "Widgets.h"

namespace {
QColor mix(const QColor &a, const QColor &b, qreal t) {
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t, a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF() + (b.blueF() - a.blueF()) * t);
}
} // namespace

// ------------------------------------------------------------------ ChoiceCard

ChoiceCard::ChoiceCard(Icons::Id icon, const QString &title, const QString &subtitle, const QString &hint,
                       QWidget *parent)
    : QWidget(parent), m_icon(icon), m_title(title), m_subtitle(subtitle), m_hint(hint) {
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::NoFocus);
    setMinimumSize(280, 320);
    m_anim.setDuration(180);
    m_anim.setEasingCurve(QEasingCurve::OutCubic);
    connect(&m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_hover = v.toReal();
        update();
    });
}

void ChoiceCard::animateTo(qreal v) {
    m_anim.stop();
    m_anim.setStartValue(m_hover);
    m_anim.setEndValue(v);
    m_anim.start();
}

void ChoiceCard::enterEvent(QEnterEvent *e) {
    QWidget::enterEvent(e);
    animateTo(1.0);
}
void ChoiceCard::leaveEvent(QEvent *e) {
    QWidget::leaveEvent(e);
    if (!hasFocus())
        animateTo(0.0);
}
void ChoiceCard::focusInEvent(QFocusEvent *e) {
    QWidget::focusInEvent(e);
    animateTo(1.0);
}
void ChoiceCard::focusOutEvent(QFocusEvent *e) {
    QWidget::focusOutEvent(e);
    animateTo(underMouse() ? 1.0 : 0.0);
}

void ChoiceCard::mouseReleaseEvent(QMouseEvent *e) {
    if (e->button() == Qt::LeftButton && rect().contains(e->position().toPoint()))
        emit clicked();
}

void ChoiceCard::keyPressEvent(QKeyEvent *e) {
    if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter || e->key() == Qt::Key_Space)
        emit clicked();
    else
        QWidget::keyPressEvent(e);
}

void ChoiceCard::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(0, -5 * m_hover);

    const QRectF r = QRectF(rect()).adjusted(6, 10, -6, -6);

    QLinearGradient bg(r.topLeft(), r.bottomRight());
    bg.setColorAt(0, mix(QColor(0x2c, 0x1d, 0x52), QColor(0x3b, 0x25, 0x73), m_hover));
    bg.setColorAt(1, mix(QColor(0x17, 0x0f, 0x2c), QColor(0x22, 0x14, 0x45), m_hover));
    p.setBrush(bg);
    p.setPen(QPen(mix(Theme::border, QColor(0xa7, 0x8b, 0xfa), m_hover), 1.5));
    p.drawRoundedRect(r, 28, 28);

    // Glow behind the icon.
    QPointF ic(r.center().x(), r.top() + r.height() * 0.36);
    QRadialGradient glow(ic, r.width() * 0.5);
    glow.setColorAt(0, QColor(167, 139, 250, int(40 + 70 * m_hover)));
    glow.setColorAt(1, QColor(167, 139, 250, 0));
    p.setPen(Qt::NoPen);
    p.setBrush(glow);
    p.drawEllipse(ic, r.width() * 0.5, r.width() * 0.5);

    const qreal s = 104;
    Icons::paint(p, m_icon, QRectF(ic.x() - s / 2, ic.y() - s / 2, s, s), mix(QColor(0xb7, 0x9c, 0xff), Qt::white, m_hover));

    QFont f = font();
    f.setPixelSize(26);
    f.setWeight(QFont::Bold);
    p.setFont(f);
    p.setPen(Theme::text);
    p.drawText(QRectF(r.left(), r.top() + r.height() * 0.60, r.width(), 36), Qt::AlignCenter, m_title);

    f.setPixelSize(13);
    f.setWeight(QFont::Normal);
    p.setFont(f);
    p.setPen(Theme::dim);
    p.drawText(QRectF(r.left() + 20, r.top() + r.height() * 0.60 + 40, r.width() - 40, 44),
               Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, m_subtitle);

    f.setPixelSize(12);
    p.setFont(f);
    p.setPen(mix(QColor(0x7d, 0x6f, 0xa8), Theme::accent, m_hover));
    p.drawText(QRectF(r.left(), r.bottom() - 40, r.width(), 24), Qt::AlignCenter, m_hint);

    if (hasFocus()) {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(0xc0, 0x84, 0xfc, 160), 2));
        p.drawRoundedRect(r.adjusted(-3, -3, 3, 3), 31, 31);
    }
}

// -------------------------------------------------------------------- HomeView

HomeView::HomeView(QWidget *parent) : QWidget(parent) {
    setObjectName("view");
    setAttribute(Qt::WA_StyledBackground);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(40, 30, 40, 30);
    root->setSpacing(0);
    root->addStretch(2);

    auto *hero = new QLabel(tr("MediaPlayer"), this);
    hero->setObjectName("hero");
    hero->setAlignment(Qt::AlignCenter);
    auto *sub = new QLabel(tr("O que quer reproduzir hoje?"), this);
    sub->setObjectName("subtle");
    sub->setAlignment(Qt::AlignCenter);
    root->addWidget(hero);
    root->addSpacing(6);
    root->addWidget(sub);
    root->addSpacing(34);

    auto *cards = new QHBoxLayout;
    cards->setSpacing(30);
    cards->addStretch(1);
    auto *video = new ChoiceCard(Icons::Id::Video, tr("Vídeo"), tr("Filmes e séries com playlist, ecrã inteiro e controlos completos"),
                                 tr("Atalho: V"), this);
    auto *audio = new ChoiceCard(Icons::Id::Music, tr("Áudio"), tr("Música com playlist e um visualizador em círculo ondulado"),
                                 tr("Atalho: A"), this);
    video->setMaximumWidth(340);
    audio->setMaximumWidth(340);
    cards->addWidget(video, 3);
    cards->addWidget(audio, 3);
    cards->addStretch(1);
    root->addLayout(cards);
    root->addStretch(3);

    auto *footer = new QHBoxLayout;
    footer->setSpacing(10);
    footer->addStretch(1);
    auto link = [&](const QString &text, const QString &tip) {
        auto *b = new QPushButton(text, this);
        b->setObjectName("pill");
        b->setToolTip(tip);
        b->setCursor(Qt::PointingHandCursor);
        b->setFocusPolicy(Qt::NoFocus);
        footer->addWidget(b);
        return b;
    };
    connect(link(tr("Atalhos"), tr("Atalhos de teclado (F1)")), &QPushButton::clicked, this, &HomeView::shortcutsRequested);
    connect(link(tr("Preferências"), tr("Preferências (Ctrl+,)")), &QPushButton::clicked, this, &HomeView::preferencesRequested);
    connect(link(tr("Sobre"), tr("Sobre o MediaPlayer")), &QPushButton::clicked, this, &HomeView::aboutRequested);
    footer->addStretch(1);
    root->addLayout(footer);

    connect(video, &ChoiceCard::clicked, this, &HomeView::videoRequested);
    connect(audio, &ChoiceCard::clicked, this, &HomeView::audioRequested);
    addShortcut(this, QKeySequence(Qt::Key_V), [this] { emit videoRequested(); });
    addShortcut(this, QKeySequence(Qt::Key_1), [this] { emit videoRequested(); });
    addShortcut(this, QKeySequence(Qt::Key_A), [this] { emit audioRequested(); });
    addShortcut(this, QKeySequence(Qt::Key_2), [this] { emit audioRequested(); });
}
