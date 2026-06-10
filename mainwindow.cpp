#include "mainwindow.h"
#include <QVBoxLayout>
#include <QProcess>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    QWidget *central = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout();

    editor = new QPlainTextEdit();
    editor->setPlaceholderText("Write your C/C++ code here...");

    analyzeBtn = new QPushButton("Analyze with Mini LLM");

    output = new QTextEdit();
    output->setReadOnly(true);

    layout->addWidget(editor);
    layout->addWidget(analyzeBtn);
    layout->addWidget(output);

    central->setLayout(layout);
    setCentralWidget(central);

    connect(analyzeBtn, &QPushButton::clicked,
            this, &MainWindow::runAnalysis);
}


void MainWindow::runAnalysis()
{
    QString code = editor->toPlainText();

    QProcess process;

    // ✅ Adjust if needed
    QString pythonExe = "python3";  
    QString scriptPath = "llm_tutor.py";

    process.start(pythonExe, QStringList() << scriptPath);

    // ✅ Check start
    if (!process.waitForStarted()) {
        output->setText("❌ Failed to start Python.\nCheck Python path.");
        return;
    }

    // ✅ Send code
    process.write(code.toUtf8());
    process.closeWriteChannel();

    // ✅ Wait for completion
    if (!process.waitForFinished()) {
        output->setText("❌ Process did not finish.");
        return;
    }

    // ✅ Get outputs
    QString stdoutData = process.readAllStandardOutput();
    QString stderrData = process.readAllStandardError();

    // ✅ Show errors if any
    if (!stderrData.isEmpty()) {
        output->setText("❌ Python Error:\n" + stderrData);
        return;
    }

    if (stdoutData.isEmpty()) {
        output->setText("⚠️ No output received.");
        return;
    }

    // ✅ Display result
    output->setText(stdoutData);
}

