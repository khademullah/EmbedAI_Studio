#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QComboBox>  // NEW: Added combo box header dependency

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
	QComboBox *styleSelector;  // NEW: Tracking object for style selection dropdown
	
	QTextEdit *outputExplanation;
	QTextEdit *outputSyntax;
	QTextEdit *outputSuggestions;
};

#endif // MAINWINDOW_H
