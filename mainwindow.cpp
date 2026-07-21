/* mainwindow.cpp */
#include "mainwindow.h"
#include <QCoreApplication>
#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QProcess>
#include <QTabWidget>
#include <QTextBlock>
#include <QTextStream>
#include <QVBoxLayout>

// ============================================================================
// CODE EDITOR COMPANION LINE REGISTERS
// ============================================================================
CodeEditor::CodeEditor(QWidget *parent) : QPlainTextEdit(parent) {
  lineNumberArea = new LineNumberArea(this);
  connect(this, &CodeEditor::blockCountChanged, this,
          &CodeEditor::updateLineNumberAreaWidth);
  connect(this, &CodeEditor::updateRequest, this,
          &CodeEditor::updateLineNumberArea);
  connect(this, &CodeEditor::cursorPositionChanged, this,
          &CodeEditor::highlightCurrentLine);
  updateLineNumberAreaWidth(0);
  highlightCurrentLine();
}
int CodeEditor::lineNumberAreaWidth() {
  int digits = 1;
  int max = qMax(1, blockCount());
  while (max >= 10) {
    max /= 10;
    digits++;
  }
  return 3 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
}
void CodeEditor::updateLineNumberAreaWidth(int) {
  setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
}
void CodeEditor::updateLineNumberArea(const QRect &rect, int dy) {
  if (dy)
    lineNumberArea->scroll(0, dy);
  else
    lineNumberArea->update(0, rect.y(), lineNumberArea->width(), rect.height());
  if (rect.contains(viewport()->rect()))
    updateLineNumberAreaWidth(0);
}
void CodeEditor::resizeEvent(QResizeEvent *e) {
  QPlainTextEdit::resizeEvent(e);
  QRect cr = contentsRect();
  lineNumberArea->setGeometry(
      QRect(cr.left(), cr.top(), lineNumberAreaWidth(), cr.height()));
}

void CodeEditor::highlightCurrentLine()
{
	QList<QTextEdit::ExtraSelection> extraSelections;

	if (!isReadOnly()) {
		QTextEdit::ExtraSelection selection;
		// FIXED: Changed current line highlight to a subtle, premium dark midnight blue
		QColor lineColor = QColor("#2A2D36");
		selection.format.setBackground(lineColor);
		selection.format.setProperty(QTextFormat::FullWidthSelection, true);
		selection.cursor = textCursor();
		selection.cursor.clearSelection();
		extraSelections.append(selection);
	}
	setExtraSelections(extraSelections);
}

void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent *event)
{
	QPainter painter(lineNumberArea);
	// FIXED: Changed sidebar background to dark graphite grey
	painter.fillRect(event->rect(), QColor("#25252D"));

	QTextBlock block = firstVisibleBlock();
	int blockNumber = block.blockNumber();
	int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
	int bottom = top + qRound(blockBoundingRect(block).height());

	while (block.isValid() && top <= event->rect().bottom()) {
		if (block.isVisible() && bottom >= event->rect().top()) {
			QString number = QString::number(blockNumber + 1);
			// FIXED: Changed font color to electric cyan for a glowing indicator look
			painter.setPen(QColor("#00E5FF"));
			painter.drawText(0, top, lineNumberArea->width() - 5, fontMetrics().height(),
			                 Qt::AlignRight, number);
		}

		block = block.next();
		top = bottom;
		bottom = top + qRound(blockBoundingRect(block).height());
		blockNumber++;
	}
}


// ============================================================================
// DUAL-TRACK WORKBENCH SECTOR INTERFACE
// ============================================================================
MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
	QWidget *central = new QWidget();
	QVBoxLayout *layout = new QVBoxLayout();
	
	// Create horizontal bar row for style choices
	QHBoxLayout *styleLayout = new QHBoxLayout();
	QLabel *styleLabel = new QLabel("🎨 Select Code Compliance Style: ");
	styleSelector = new QComboBox();
	styleSelector->addItem("Linux Kernel");
	styleSelector->addItem("Google C++ Style");
	styleSelector->addItem("LLVM Style");
	styleLayout->addWidget(styleLabel);
	styleLayout->addWidget(styleSelector);
	styleLayout->addStretch();

	editor = new CodeEditor();
	editor->setPlaceholderText("Write your C/C++ source code or bare-metal firmware here...");
	
	QHBoxLayout *btnLayout = new QHBoxLayout();
	desktopAnalyzeBtn = new QPushButton("💻 Run Desktop C++ Engine");
	embeddedBuildBtn = new QPushButton("🛡️ Build ARM Firmware");
	btnLayout->addWidget(desktopAnalyzeBtn);
	btnLayout->addWidget(embeddedBuildBtn);
	
	tabsContainer = new QTabWidget();
	outputExplanation = new QTextEdit(); outputExplanation->setReadOnly(true);
	outputSyntax = new QTextEdit(); outputSyntax->setReadOnly(true);
	outputSuggestions = new QTextEdit(); outputSuggestions->setReadOnly(true);
	outputDisassembly = new QTextEdit(); outputDisassembly->setReadOnly(true);
	outputHexDump = new QTextEdit(); outputHexDump->setReadOnly(true);
	outputMemoryMap = new QTextEdit(); outputMemoryMap->setReadOnly(true);
	
	QFont monoFont("Monospace", 9);
	outputDisassembly->setFont(monoFont);
	outputHexDump->setFont(monoFont);
	outputMemoryMap->setFont(monoFont);

	tabsContainer->addTab(outputExplanation, "📊 Code Knowledge");
	tabsContainer->addTab(outputSyntax, "⚠️ Syntax Checker");
	tabsContainer->addTab(outputSuggestions, "💡 Assistant Suggestions");
	tabsContainer->addTab(outputDisassembly, "🛠️ ARM Assembly (.dis)");
	tabsContainer->addTab(outputHexDump, "💾 Hexadecimal (.hex)");
	tabsContainer->addTab(outputMemoryMap, "📈 Memory Sections & Size");
	
	layout->addWidget(editor, 3);
	layout->addLayout(styleLayout);
	layout->addLayout(btnLayout);
	layout->addWidget(tabsContainer, 2);
	
	central->setLayout(layout);
	setCentralWidget(central);
	
	// ============================================================================
	// FIXED: CYBERPUNK DARK MODE STYLESHEET WITH EXPLICIT ACCENT SEPARATIONS
	// ============================================================================
	QString globalStyle = 
		"QMainWindow { background-color: #121214; }"
		"QLabel { color: #FFFFFF; font-weight: bold; font-family: 'Segoe UI'; }"
		"QComboBox { background-color: #25252D; color: #FFFFFF; border: 1px solid #3A3A4A; padding: 4px; border-radius: 4px; min-width: 120px; }"
		"QComboBox::drop-down { border: none; }"
		"QComboBox QAbstractItemView { background-color: #25252D; color: #FFFFFF; selection-background-color: #00E5FF; }"
		
		// Tier 1: Slate Blue Styling for the Desktop C++ Engine Button
		"QPushButton#desktopAnalyzeBtn { background-color: #2A3A4A; color: #FFFFFF; font-weight: bold; border-radius: 4px; padding: 8px; border: 1px solid #3E4E5E; }"
		"QPushButton#desktopAnalyzeBtn::hover { background-color: #3A4A5A; border-color: #00E5FF; }"
		"QPushButton#desktopAnalyzeBtn:pressed { background-color: #1A2A3A; }"
		
		// Tier 2: Microcontroller Green Styling for the Bare-Metal Firmware Build Button
		"QPushButton#embeddedBuildBtn { background-color: #1E4620; color: #FFFFFF; font-weight: bold; border-radius: 4px; padding: 8px; border: 1px solid #2E5630; }"
		"QPushButton#embeddedBuildBtn::hover { background-color: #2E5630; border-color: #00FF66; }"
		"QPushButton#embeddedBuildBtn:pressed { background-color: #0E2610; }"
		
		// Text Window Viewports and Sidebar Configuration Layouts
		"QPlainTextEdit, QTextEdit { background-color: #1E1E24; color: #D4D4D8; border: 1px solid #2D2D3A; border-radius: 4px; font-family: 'Consolas', 'Monospace'; font-size: 10pt; }"
		"QTabWidget::pane { border: 1px solid #2D2D3A; background-color: #1E1E24; top: -1px; }"
		"QTabBar::tab { background-color: #25252D; color: #8A8A9A; border: 1px solid #2D2D3A; padding: 6px 12px; border-top-left-radius: 4px; border-top-right-radius: 4px; font-weight: bold; }"
		"QTabBar::tab:selected { background-color: #1E1E24; color: #00E5FF; border-bottom-color: #1E1E24; border-top: 2px solid #00E5FF; }"
		"QTabBar::tab:hover { background-color: #2D2D3A; color: #FFFFFF; }";
	
	// Map explicit unique internal object identifiers to link correctly with our stylesheet
	desktopAnalyzeBtn->setObjectName("desktopAnalyzeBtn");
	embeddedBuildBtn->setObjectName("embeddedBuildBtn");
	this->setStyleSheet(globalStyle);

	// FIXED: Pruned legacy undefined 'analyzeBtn' connection line entirely to eliminate build errors
	connect(desktopAnalyzeBtn, &QPushButton::clicked, this, &MainWindow::runDesktopAnalysis);
	connect(embeddedBuildBtn, &QPushButton::clicked, this, &MainWindow::runEmbeddedBuild);
}


// ----------------------------------------------------------------------------
// PIPELINE CHANNEL A: DESKTOP EXPERT ANALYSIS ENGINE (CLANG AST PASS)
// ----------------------------------------------------------------------------
void MainWindow::runDesktopAnalysis() {
  QString rawCode = editor->toPlainText();
  if (rawCode.trimmed().isEmpty())
    return;

  tabsContainer->setCurrentIndex(
      0); // Automatically shift view focus to Knowledge Tab
  outputExplanation->setText("Analyzing local token maps...");
  outputSyntax->setText("Parsing AST tree structures...");
  outputSuggestions->setText("Generating model suggestions...");

  QString preFormatSnapshot = rawCode;
  bool codeWasFormatted = false;
  QString currentStyleName = styleSelector->currentText();
  QString formatStyleParam = "LLVM";

  if (currentStyleName == "Linux Kernel") {
    formatStyleParam = "{BasedOnStyle: LLVM, UseTab: Always, IndentWidth: 8, "
                       "TabWidth: 8, BreakBeforeBraces: Linux}";
  } else if (currentStyleName == "Google C++ Style") {
    formatStyleParam = "Google";
  } else if (currentStyleName == "LLVM Style") {
    formatStyleParam = "LLVM";
  }

  QProcess formatProcess;
  formatProcess.start("clang-format", QStringList()
                                          << "-style=" + formatStyleParam
                                          << "-assume-filename=main.cpp");
  if (formatProcess.waitForStarted(1000)) {
    formatProcess.write(rawCode.toUtf8());
    formatProcess.closeWriteChannel();
    if (formatProcess.waitForFinished(1000)) {
      QString formattedCode =
          QString::fromUtf8(formatProcess.readAllStandardOutput());
      if (!formattedCode.isEmpty()) {
        if (formattedCode.trimmed() != preFormatSnapshot.trimmed())
          codeWasFormatted = true;
        editor->setPlainText(formattedCode);
        rawCode = formattedCode;
      }
    }
  }

  QProcess analysisProcess;
  analysisProcess.start(
      "python3", QStringList() << QCoreApplication::applicationDirPath() +
                                      "/llm_tutor.py");
  if (!analysisProcess.waitForStarted(2000)) {
    outputExplanation->setText(
        "❌ Failed to initiate Python script execution engine.");
    return;
  }

  analysisProcess.write(rawCode.toUtf8());
  analysisProcess.closeWriteChannel();
  analysisProcess.waitForFinished(4000);

  QString stdoutData =
      QString::fromUtf8(analysisProcess.readAllStandardOutput());
  QString stderrData =
      QString::fromUtf8(analysisProcess.readAllStandardError());
  if (!stderrData.isEmpty()) {
    outputExplanation->setText("❌ Engine Error:\n" + stderrData);
    return;
  }

  QStringList blocks = stdoutData.split("\n\n");
  QString explanationContent = "", syntaxContent = "", suggestionContent = "";
  for (const QString &block : blocks) {
    if (block.contains("=== FEATURES ===") ||
        block.contains("=== FUNCTIONS ===") ||
        block.contains("=== DATASET KNOWLEDGE ==="))
      explanationContent += block + "\n\n";
    else if (block.contains("=== SYNTAX CHECK ==="))
      syntaxContent += block;
    else if (block.contains("=== SUGGESTIONS ==="))
      suggestionContent += block;
  }

  if (codeWasFormatted) {
    QString formatBanner = QString("✨ <b>[SYSTEM NOTICE]:</b> Your source "
                                   "code layout has been automatically "
                                   "re-formatted to satisfy strict <b>%1</b> "
                                   "compliance standards!<br><br>")
                               .arg(currentStyleName);
    explanationContent = formatBanner + explanationContent;
    suggestionContent = formatBanner + suggestionContent;
  }

  outputExplanation->setHtml(
      explanationContent.isEmpty() ? stdoutData : explanationContent.trimmed());
  outputSyntax->setText(syntaxContent.isEmpty() ? "✅ Passed validation."
                                                : syntaxContent.trimmed());
  outputSuggestions->setHtml(suggestionContent.isEmpty()
                                 ? "✅ Layout compliant."
                                 : suggestionContent.trimmed());
}

// ----------------------------------------------------------------------------
// PIPELINE CHANNEL B: BARE-METAL EMBEDDED COMPILER EXECUTION (ARM TOOLCHAIN
// PASS)
// ----------------------------------------------------------------------------
// ----------------------------------------------------------------------------
// PIPELINE CHANNEL B: BARE-METAL EMBEDDED COMPILER EXECUTION (ARM TOOLCHAIN PASS)
// ----------------------------------------------------------------------------
void MainWindow::runEmbeddedBuild()
{
	QString rawCode = editor->toPlainText();
	if (rawCode.trimmed().isEmpty()) {
		return;
	}

	// 1. Shift UI focus directly to the ARM Assembly Tab and set processing status text
	tabsContainer->setCurrentIndex(3); 
	outputSyntax->setText("Compiling freestanding firmware buffers...");
	outputDisassembly->setText("Invoking arm-none-eabi-objdump toolchain engine...");
	outputHexDump->setText("Invoking arm-none-eabi-objcopy ihex engine...");
	outputMemoryMap->setText("Invoking allocation size checking diagnostics...");

	// ============================================================================
	// FIXED: ADDED IN-PLACE AUTOMATED CLANG-FORMAT ENGINE TO BARE-METAL PIPELINE
	// ============================================================================
	QString currentStyleName = styleSelector->currentText();
	QString formatStyleParam = "LLVM";

	if (currentStyleName == "Linux Kernel") {
		formatStyleParam = "{BasedOnStyle: LLVM, UseTab: Always, IndentWidth: 8, "
		                   "TabWidth: 8, BreakBeforeBraces: Linux, AllowShortBlocksOnASingleLine: false}";
	} else if (currentStyleName == "Google C++ Style") {
		formatStyleParam = "Google";
	} else if (currentStyleName == "LLVM Style") {
		formatStyleParam = "LLVM";
	}
	
	QProcess formatProcess;
	formatProcess.start("clang-format", QStringList() << "-style=" + formatStyleParam << "-assume-filename=main.cpp");
	if (formatProcess.waitForStarted(1000)) {
		formatProcess.write(rawCode.toUtf8());
		formatProcess.closeWriteChannel();
		if (formatProcess.waitForFinished(1000)) {
			QString formattedCode = QString::fromUtf8(formatProcess.readAllStandardOutput());
			if (!formattedCode.isEmpty()) {
				// Re-flush the styled code buffer back into the code box view frame
				editor->setPlainText(formattedCode);
				rawCode = formattedCode; 
			}
		}
	}

	// Dump current formatted buffer to a physical file disk context for cross-toolchain ingestion
	QString appDirPath = QCoreApplication::applicationDirPath();
	QString sourceFilePath = appDirPath + "/firmware_buffer.c";
	QFile sourceFile(sourceFilePath);
	if (sourceFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
		QTextStream out(&sourceFile); 
		out << rawCode; 
		sourceFile.close();
	}

	// 2. Invoke the bare-metal Cross-Compiler (G++)
	QProcess gccProcess;
	QString objectPath = appDirPath + "/firmware_buffer.o";
	QString elfPath = appDirPath + "/firmware.elf";

	QStringList gccArgs;
	gccArgs << "-c" << "-mcpu=cortex-r8" << "-nostdlib" << "-ffreestanding" 
	        << "-Wall" << "-Wextra" << "-Werror" << "-g" 
	        << sourceFilePath << "-o" << objectPath;
	
	gccProcess.start("arm-none-eabi-g++", gccArgs);
	if (!gccProcess.waitForFinished(3000) || gccProcess.exitCode() != 0) {
		QString compilerErrors = QString::fromUtf8(gccProcess.readAllStandardError());
		
		// Shift visual focus back to the Syntax pane if a compile error breaks the chain
		tabsContainer->setCurrentIndex(1); 
		
		if (compilerErrors.contains("requires_hosted") || compilerErrors.contains("freestanding mode") || compilerErrors.contains("iostream")) {
			outputSyntax->setText("❌ GCC Cross-Compilation Freestanding Violation:\n" + compilerErrors + 
			                      "\n\n⚡ <b>Embedded Core Insight:</b> Standard hosted C++ headers (like <code>&lt;iostream&gt;</code>) "
			                      "rely on an underlying OS and are banned in un-hosted freestanding mode. "
			                      "Replace with raw arrays or lightweight headers like <code>&lt;stdint.h&gt;</code>!");
		} else {
			outputSyntax->setText("❌ GCC Cross-Compilation Error:\n" + compilerErrors);
		}
		return;
	}

	// 3. Core Linker Pass (LD)
	QProcess ldProcess;
	QStringList ldArgs; 
	ldArgs << "-nostdlib" << objectPath << "-o" << elfPath;
	ldProcess.start("arm-none-eabi-ld", ldArgs); 
	if (!ldProcess.waitForFinished(2000)) {
		outputSyntax->setText("❌ Linker operation timed out.");
		return;
	}

	// 4. Generate Low-Level Machine Disassembly Output
	QProcess objdumpProcess;
	objdumpProcess.start("arm-none-eabi-objdump", QStringList() << "-S" << "-d" << elfPath);
	if (objdumpProcess.waitForFinished(2000)) {
		outputDisassembly->setText(QString::fromUtf8(objdumpProcess.readAllStandardOutput()));
	}

	// 5. Generate Hexadecimal Intel Binary Record Image
	QProcess objcopyHexProcess;
	objcopyHexProcess.start("arm-none-eabi-objcopy", QStringList() << "-O" << "ihex" << elfPath << "/dev/stdout");
	if (objcopyHexProcess.waitForFinished(2000)) {
		outputHexDump->setText(QString::fromUtf8(objcopyHexProcess.readAllStandardOutput()));
	}

	// 6. Extract ELF Section Headers Table
	QProcess readelfProcess;
	readelfProcess.start("arm-none-eabi-readelf", QStringList() << "-S" << elfPath);
	QString memoryProfileMap = "";
	if (readelfProcess.waitForFinished(2000)) {
		memoryProfileMap += "=== NATIVE ELF SECTION HEADER TABLE ===\n";
		memoryProfileMap += QString::fromUtf8(readelfProcess.readAllStandardOutput()) + "\n";
	}

	// 7. Compute Flash Allocation Footprint Footprint Tally
	QProcess sizeProcess;
	sizeProcess.start("arm-none-eabi-size", QStringList() << elfPath);
	if (sizeProcess.waitForFinished(2000)) {
		memoryProfileMap += "=== HARDWARE STORAGE ALLOCATION BLOCK SIZE CHECK ===\n";
		memoryProfileMap += QString::fromUtf8(sizeProcess.readAllStandardOutput());
	}
	
	outputMemoryMap->setText(memoryProfileMap);
	outputSyntax->setText("✅ Embedded firmware compilation pass complete. Binary footprints extracted successfully.");
}


