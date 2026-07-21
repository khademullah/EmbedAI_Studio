#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QComboBox>
#include <QWidget>

// Forward declaration to ensure smooth layout linkage mappings
class LineNumberArea;

// ----------------------------------------------------------------------------
// PROGRESSIVE UPGRADE: Custom Sub-Class Handling Line Number Sidebar Drawing
// ----------------------------------------------------------------------------
class CodeEditor : public QPlainTextEdit
{
	Q_OBJECT
public:
	CodeEditor(QWidget *parent = nullptr);
	void lineNumberAreaPaintEvent(QPaintEvent *event);
	int lineNumberAreaWidth();

protected:
	void resizeEvent(QResizeEvent *event) override;

private slots:
	void updateLineNumberAreaWidth(int newBlockCount);
	void highlightCurrentLine();
	void updateLineNumberArea(const QRect &rect, int dy);

private:
	QWidget *lineNumberArea;
};

class LineNumberArea : public QWidget
{
public:
	LineNumberArea(CodeEditor *editor) : QWidget(editor), codeEditor(editor) {}
	QSize sizeHint() const override { return QSize(codeEditor->lineNumberAreaWidth(), 0); }

protected:
	void paintEvent(QPaintEvent *event) override { codeEditor->lineNumberAreaPaintEvent(event); }

private:
	CodeEditor *codeEditor;
};

// ----------------------------------------------------------------------------
// PRIMARY APPLICATION WINDOW CONTAINER
// ----------------------------------------------------------------------------
class MainWindow : public QMainWindow
{
	Q_OBJECT
public:
	MainWindow(QWidget *parent = nullptr);

private slots:
	void runAnalysis();

private:
	CodeEditor *editor; // FIXED: Upgraded from QPlainTextEdit to our smart CodeEditor
	QPushButton *analyzeBtn;
	QComboBox *styleSelector;
	
	QTextEdit *outputExplanation;
	QTextEdit *outputSyntax;
	QTextEdit *outputSuggestions;
};

#endif // MAINWINDOW_H
