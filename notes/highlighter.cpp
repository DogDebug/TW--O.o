#include "highlighter.h"
#include <QRegularExpression>

void MarkdownHighlighter::highlightBlock(const QString &text)
{
    const bool code = previousBlockState() == 1;
    const bool fence = text.trimmed().startsWith("```");
    setCurrentBlockState(code != fence ? 1 : 0);
    if (code || fence)
    {
        setFormat(0, text.size(), QColor("#985219"));
        return;
    }
    static const QRegularExpression heading("^#{1,6}\\s");
    static const QRegularExpression inlineCode("`[^`]+`");
    static const QRegularExpression bold(R"(\*\*[^*]+\*\*)");
    static const QRegularExpression list(R"(^\s*([-*+]|\d+\.)\s)");
    QTextCharFormat emph;
    emph.setFontWeight(QFont::Bold);
    emph.setForeground(QColor("#3455ae"));
    if (heading.match(text).hasMatch())
        setFormat(0, text.size(), emph);
    if (text.startsWith('>'))
        setFormat(0, text.size(), QColor("#367c68"));
    auto marker = list.match(text);
    if (marker.hasMatch())
        setFormat(0, marker.capturedLength(), emph);
    auto matches = bold.globalMatch(text);
    while (matches.hasNext())
    {
        auto m = matches.next();
        setFormat(m.capturedStart(), m.capturedLength(), emph);
    }
    matches = inlineCode.globalMatch(text);
    while (matches.hasNext())
    {
        auto m = matches.next();
        setFormat(m.capturedStart(), m.capturedLength(), QColor("#a05023"));
    }
}
