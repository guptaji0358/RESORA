#pragma once
// Read-only, selectable message text that wraps anywhere, so a long path without spaces can neither widen
// nor get cut off (QLabel only wraps between words). Its height follows the text; the text stays exact.
#include <QTextEdit>

class WrapText : public QTextEdit
{
public:
    explicit WrapText(QWidget *parent = nullptr);

    void setText(const QString &text) { setPlainText(text); }
    QString text() const { return toPlainText(); }
    void setColor(const QString &color = QString());  // empty: the normal text colour
};
