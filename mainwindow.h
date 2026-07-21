#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextEdit>

class MainWindow : public QMainWindow
{
	Q_OBJECT
public:
	MainWindow(QWidget *parent = nullptr);

private slots:
	void runAnalysis();

private:
	QPlainTextEdit *editor;
	QPushButton *analyzeBtn;
	
	// Bounded Tab Data Tracking Fields
	QTextEdit *outputExplanation;
	QTextEdit *outputSyntax;
	QTextEdit *outputSuggestions;
};

#endif // MAINWINDOW_H
