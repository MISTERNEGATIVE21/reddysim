#include "sv_highlighter.h"

#include <QColor>
#include <QFont>

SvHighlighter::SvHighlighter(QTextDocument *parent, bool isLight)
    : QSyntaxHighlighter(parent), m_isLight(isLight) {
    rebuildRules();
}

void SvHighlighter::setLightTheme(bool isLight) {
    if (m_isLight == isLight)
        return;
    m_isLight = isLight;
    rebuildRules();
    rehighlight();
}

void SvHighlighter::rebuildRules() {
    m_rules.clear();

    QTextCharFormat kwFmt;
    kwFmt.setForeground(QColor(m_isLight ? "#b91c1c" : "#fb7185"));
    kwFmt.setFontWeight(QFont::Bold);

    QTextCharFormat typeFmt;
    typeFmt.setForeground(QColor(m_isLight ? "#0369a1" : "#38bdf8"));

    QTextCharFormat dirFmt;
    dirFmt.setForeground(QColor(m_isLight ? "#7c3aed" : "#c084fc"));
    dirFmt.setFontWeight(QFont::DemiBold);

    QTextCharFormat sysFmt;
    sysFmt.setForeground(QColor(m_isLight ? "#b45309" : "#fbbf24"));

    QTextCharFormat preprocFmt;
    preprocFmt.setForeground(QColor(m_isLight ? "#be123c" : "#f472b6"));

    QTextCharFormat numFmt;
    numFmt.setForeground(QColor(m_isLight ? "#15803d" : "#4ade80"));

    QTextCharFormat strFmt;
    strFmt.setForeground(QColor(m_isLight ? "#a16207" : "#fde68a"));

    m_commentFmt.setForeground(QColor(m_isLight ? "#64748b" : "#64748b"));
    m_commentFmt.setFontItalic(true);

    const QStringList keywords = {
        "module", "endmodule", "assign", "always", "always_ff", "always_comb",
        "always_latch", "initial", "begin", "end", "if", "else", "case",
        "casez", "casex", "default", "endcase", "for", "while", "repeat",
        "return", "function", "endfunction", "task", "endtask", "generate",
        "endgenerate", "genvar", "package", "endpackage", "import", "export",
        "interface", "endinterface", "modport", "typedef", "enum", "struct",
        "class", "endclass", "extends", "new", "virtual", "rand", "randc",
        "constraint", "inside", "assert", "property", "sequence", "disable",
        "iff", "unique", "priority", "automatic", "posedge", "negedge", "or"
    };
    for (const QString &kw : keywords) {
        m_rules.append({QRegularExpression(QStringLiteral("\\b%1\\b").arg(kw)), kwFmt});
    }

    const QStringList types = {
        "wire", "reg", "logic", "bit", "byte", "int", "integer",
        "shortint", "longint", "signed", "unsigned", "string", "void"
    };
    for (const QString &tp : types) {
        m_rules.append({QRegularExpression(QStringLiteral("\\b%1\\b").arg(tp)), typeFmt});
    }

    const QStringList dirs = {
        "input", "output", "inout", "parameter", "localparam"
    };
    for (const QString &d : dirs) {
        m_rules.append({QRegularExpression(QStringLiteral("\\b%1\\b").arg(d)), dirFmt});
    }

    // Sized Verilog literals & decimal/hex numbers
    m_rules.append({QRegularExpression(QStringLiteral("\\b\\d+'[sS]?[bBhHoOdD][0-9a-fA-FxXzZ_?]+\\b")), numFmt});
    m_rules.append({QRegularExpression(QStringLiteral("\\b\\d+\\b")), numFmt});
    m_rules.append({QRegularExpression(QStringLiteral("'[01xzXZ]")), numFmt});

    // System tasks & functions ($display, $clog2, $readmemh, ...)
    m_rules.append({QRegularExpression(QStringLiteral("\\$[A-Za-z_][A-Za-z0-9_]*")), sysFmt});

    // Preprocessor directives & macro refs (`define, `ifdef, `NAME)
    m_rules.append({QRegularExpression(QStringLiteral("`[A-Za-z_][A-Za-z0-9_]*")), preprocFmt});

    // Expect/stim keywords (omit SV keywords like `always` so .v/.sv highlighting stays intact)
    m_rules.append({QRegularExpression(QStringLiteral("\\b(transitions|never_xz|eventually|range|check|tick|print)\\b")), sysFmt});

    // Strings
    m_rules.append({QRegularExpression(QStringLiteral("\"[^\"\\\\]*(\\\\.[^\"\\\\]*)*\"")), strFmt});

    // Single-line comments
    m_rules.append({QRegularExpression(QStringLiteral("//[^\n]*")), m_commentFmt});

    m_commentStart = QRegularExpression(QStringLiteral("/\\*"));
    m_commentEnd = QRegularExpression(QStringLiteral("\\*/"));
}

void SvHighlighter::highlightBlock(const QString &text) {
    // Skip very long lines for quadratic layout safety (still scan block comments below)
    if (text.size() <= 4000) {
        for (const auto &rule : m_rules) {
            auto it = rule.pattern.globalMatch(text);
            while (it.hasNext()) {
                auto match = it.next();
                setFormat(match.capturedStart(), match.capturedLength(), rule.format);
            }
        }
    }

    // Multi-line /* ... */ comments
    setCurrentBlockState(0);
    qsizetype startIdx = 0;
    if (previousBlockState() != 1)
        startIdx = text.indexOf(m_commentStart);

    while (startIdx >= 0) {
        auto endMatch = m_commentEnd.match(text, startIdx);
        qsizetype endIdx = endMatch.capturedStart();
        qsizetype commentLen = 0;
        if (endIdx == -1) {
            setCurrentBlockState(1);
            commentLen = text.length() - startIdx;
        } else {
            commentLen = endIdx - startIdx + endMatch.capturedLength();
        }
        setFormat(startIdx, commentLen, m_commentFmt);
        startIdx = text.indexOf(m_commentStart, startIdx + commentLen);
    }
}
