#include "mainwindow.h"
#include <QVBoxLayout>
#include <QProcess>
#include <QCoreApplication>
#include <QTabWidget>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
	QWidget *central = new QWidget();
	QVBoxLayout *layout = new QVBoxLayout();
	
	// Code Editor Window Aperture Frame
	editor = new QPlainTextEdit();
	editor->setPlaceholderText("Write your C/C++ code here...");
	
	analyzeBtn = new QPushButton("Analyze with Mini LLM");
	
	// PROGRESSIVE UPGRADE: Tabbed Analytics Panel Container Hub
	QTabWidget *tabs = new QTabWidget();
	
	outputExplanation = new QTextEdit();
	outputExplanation->setReadOnly(true);
	
	outputSyntax = new QTextEdit();
	outputSyntax->setReadOnly(true);
	
	outputSuggestions = new QTextEdit();
	outputSuggestions->setReadOnly(true);
	
	tabs->addTab(outputExplanation, "📊 Code Knowledge");
	tabs->addTab(outputSyntax, "⚠️ Syntax Checker");
	tabs->addTab(outputSuggestions, "💡 Assistant Suggestions");
	
	layout->addWidget(editor, 3); // Gives more vertical headroom spacing weight to the editor
	layout->addWidget(analyzeBtn);
	layout->addWidget(tabs, 2);   // Allocates comfortable display boundaries for output tabs
	
	central->setLayout(layout);
	setCentralWidget(central);
	
	connect(analyzeBtn, &QPushButton::clicked, this, &MainWindow::runAnalysis);
}

void MainWindow::runAnalysis()
{
	QString code = editor->toPlainText();
	QProcess process;
	
	QString pythonExe = "python3";
	QString scriptPath = QCoreApplication::applicationDirPath() + "/llm_tutor.py";
	
	process.start(pythonExe, QStringList() << scriptPath);
	
	if (!process.waitForStarted()) {
		outputExplanation->setText("❌ Failed to start Python script execution engine.");
		return;
	}
	
	process.write(code.toUtf8());
	process.closeWriteChannel();
	
	if (!process.waitForFinished()) {
		outputExplanation->setText("❌ Process execution window frame timeout error.");
		return;
	}
	
	QString stdoutData = process.readAllStandardOutput();
	QString stderrData = process.readAllStandardError();
	
	if (!stderrData.isEmpty()) {
		outputExplanation->setText("❌ Python Engine Runtime Trace Error:\n" + stderrData);
		return;
	}
	
	if (stdoutData.isEmpty()) {
		outputExplanation->setText("⚠️ Standard output empty buffer received.");
		return;
	}

	// PROGRESSIVE UPGRADE: Intelligently parse the backend payload back into individual tab frames
	QStringList blocks = stdoutData.split("\n\n");
	
	QString explanationContent = "";
	QString syntaxContent = "";
	QString suggestionContent = "";

	for (const QString &block : blocks) {
		if (block.contains("=== FEATURES ===") || block.contains("=== FUNCTIONS ===") || block.contains("=== DATASET KNOWLEDGE ===")) {
			explanationContent += block + "\n\n";
		} else if (block.contains("=== SYNTAX CHECK ===")) {
			syntaxContent += block;
		} else if (block.contains("=== SUGGESTIONS ===")) {
			suggestionContent += block;
		}
	}

	// Flush targeted data tracking segments directly into their corresponding designated text widgets
	outputExplanation->setText(explanationContent.trimmed());
	outputSyntax->setText(syntaxContent.trimmed());
	outputSuggestions->setText(suggestionContent.trimmed());
}
