#include "widgets/controls/wraptext.h"

#include <QAbstractTextDocumentLayout>
#include <QTextDocument>
#include <QtMath>

WrapText::WrapText(QWidget *parent) : QTextEdit(parent)
{
    setReadOnly(true);
    setFrameShape(QFrame::NoFrame);
    setFocusPolicy(Qt::ClickFocus);  // selectable, but not a Tab stop
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    document()->setDocumentMargin(0);
    setColor();
    connect(document()->documentLayout(), &QAbstractTextDocumentLayout::documentSizeChanged, this,
            [this](const QSizeF &s) { setFixedHeight(qCeil(s.height())); });
}

void WrapText::setColor(const QString &color)
{
    setStyleSheet(QStringLiteral("QTextEdit{background:transparent;border:0;padding:0;color:%1;}")
                      .arg(color.isEmpty() ? QStringLiteral("#EFE9DD") : color));
}
