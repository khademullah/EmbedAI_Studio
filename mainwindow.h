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
    QTextEdit *output;
    QPushButton *analyzeBtn;
};

#endif
