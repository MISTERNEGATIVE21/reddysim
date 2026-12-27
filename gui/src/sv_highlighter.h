#pragma once

#include <QSyntaxHighlighter>
#include <QTextCharFormat>
#include <QRegularExpression>
#include <QVector>

class SvHighlighter : public QSyntaxHighlighter {
    Q_OBJECT
public:
    explicit SvHighlighter(QTextDocument *parent = nullptr, bool isLight = false);
    void setLightTheme(bool isLight);

protected:
    void highlightBlock(const QString &text) override;

private:
    struct Rule {
        QRegularExpression pattern;
        QTextCharFormat format;
    };

    void rebuildRules();

    bool m_isLight = false;
    QVector<Rule> m_rules;
    QTextCharFormat m_commentFmt;
    QRegularExpression m_commentStart;
    QRegularExpression m_commentEnd;
};
