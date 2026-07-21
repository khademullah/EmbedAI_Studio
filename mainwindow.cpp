#include "mainwindow.h"
#include <QVBoxLayout>
#include <QProcess>
#include <QCoreApplication>
#include <QTabWidget>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
	QWidget *central = new QWidget();
	QVBoxLayout *layout = new QVBoxLayout();
	
	editor = new QPlainTextEdit();
	editor->setPlaceholderText("Write your C/C++ code here...");
	
	analyzeBtn = new QPushButton("Analyze with Mini LLM");
	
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
	
	layout->addWidget(editor, 3);
	layout->addWidget(analyzeBtn);
	layout->addWidget(tabs, 2);
	
	central->setLayout(layout);
	setCentralWidget(central);
	
	connect(analyzeBtn, &QPushButton::clicked, this, &MainWindow::runAnalysis);
}

void MainWindow::runAnalysis()
{
	QString rawCode = editor->toPlainText();
	if (rawCode.trimmed().isEmpty()) return;

	outputExplanation->setText("Analyzing token profiles...");
	outputSyntax->setText("Parsing tree nodes...");
	outputSuggestions->setText("Generating recommendations...");

		// ============================================================================
	// TIER 1: FIX - NATIVE INLINE LINUX/ZEPHYR KERNEL STYLE RULES
	// ============================================================================
	QProcess formatProcess;
	QString formatExe = "clang-format";
	QStringList formatArgs;
	
	// Define the exact compliance rules: 8-char tabs, Linux brace breaking rules
	QString kernelStyle = "{BasedOnStyle: LLVM, UseTab: Always, IndentWidth: 8, "
	                      "TabWidth: 8, BreakBeforeBraces: Linux, AllowShortBlocksOnASingleLine: false}";
	
	// -style: Passes the inline custom rules securely
	// -assume-filename: Forces C++ context handling over standard input pipes
	formatArgs << "-style=" + kernelStyle << "-assume-filename=main.cpp"; 
	
	formatProcess.start(formatExe, formatArgs);
	if (formatProcess.waitForStarted(1500)) {
		formatProcess.write(rawCode.toUtf8());
		formatProcess.closeWriteChannel();
		
		if (formatProcess.waitForFinished(1500)) {
			QString formattedCode = QString::fromUtf8(formatProcess.readAllStandardOutput());
			QString formatError = QString::fromUtf8(formatProcess.readAllStandardError());
			
			if (!formattedCode.isEmpty()) {
				editor->setPlainText(formattedCode);
				rawCode = formattedCode; 
			} else if (!formatError.isEmpty()) {
				outputSyntax->setText("❌ Clang-Format Linter Error:\n" + formatError.trimmed());
				return;
			}
		}
	} else {
		outputSyntax->setText("❌ Failed to launch 'clang-format' on the host system.");
		return;
	}


	// ============================================================================
	// TIER 2: ADVANCED COMPILER FRONTEND AST PYTHON ANALYSIS ENGINE
	// ============================================================================
	QProcess analysisProcess;
	QString pythonExe = "python3";
	QString scriptPath = QCoreApplication::applicationDirPath() + "/llm_tutor.py";
	
	analysisProcess.start(pythonExe, QStringList() << scriptPath);
	if (!analysisProcess.waitForStarted(3000)) {
		outputExplanation->setText("❌ Failed to initiate Python script execution engine.");
		return;
	}
	
	analysisProcess.write(rawCode.toUtf8());
	analysisProcess.closeWriteChannel();
	
	if (!analysisProcess.waitForFinished(5000)) {
		outputExplanation->setText("❌ Analytical processing timeout error.");
		return;
	}
	
	QString stdoutData = QString::fromUtf8(analysisProcess.readAllStandardOutput());
	QString stderrData = QString::fromUtf8(analysisProcess.readAllStandardError());
	
	if (!stderrData.isEmpty()) {
		outputExplanation->setText("❌ Python Engine Runtime Trace Error:\n" + stderrData);
		return;
	}
	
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

	outputExplanation->setText(explanationContent.isEmpty() ? stdoutData : explanationContent.trimmed());
	outputSyntax->setText(syntaxContent.isEmpty() ? "✅ Passed validation." : syntaxContent.trimmed());
	outputSuggestions->setText(suggestionContent.isEmpty() ? "✅ Layout compliant." : suggestionContent.trimmed());
}
