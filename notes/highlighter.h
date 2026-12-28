#pragma once
#include <QSyntaxHighlighter>

class MarkdownHighlighter : public QSyntaxHighlighter
{
  public:
    using QSyntaxHighlighter::QSyntaxHighlighter;

  protected:
    void highlightBlock(const QString &text) override;
};
