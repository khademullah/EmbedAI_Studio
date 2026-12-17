/* mainwindow.cpp */
#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QLabel>
#include <QProcess>
#include <QCoreApplication>
#include <QTabWidget>
#include <QPainter>
#include <QTextBlock>
#include <QFile>
#include <QTextStream>


CComplianceHighlighter::CComplianceHighlighter(QTextDocument *parent)
	: QSyntaxHighlighter(parent)
{
	HighlightingRule rule;

	keywordFormat.setForeground(QColor("#FF007F"));
	keywordFormat.setFontWeight(QFont::Bold);
	QStringList keywordPatterns;
	keywordPatterns << "\\bchar\\b" << "\\bclass\\b" << "\\bconst\\b"
	                << "\\belse\\b" << "\\bfor\\b" << "\\bif\\b"
	                << "\\breturn\\b" << "\\bstruct\\b" << "\\bwhile\\b"
	                << "\\bextern\\b" << "\\bvolatile\\b";
	for (const QString &pattern : keywordPatterns) {
		rule.pattern = QRegularExpression(pattern);
		rule.format = keywordFormat;
		highlightingRules.append(rule);
	}

	typeFormat.setForeground(QColor("#00FF66"));
	typeFormat.setFontWeight(QFont::Bold);
	QStringList typePatterns;
	typePatterns << "\\bint\\b" << "\\bvoid\\b" << "\\bfloat\\b" << "\\bbool\\b"
	             << "\\buint32_t\\b" << "\\buint16_t\\b" << "\\buint8_t\\b"
	             << "\\bpcie_bdf_t\\b";
	for (const QString &pattern : typePatterns) {
		rule.pattern = QRegularExpression(pattern);
		rule.format = typeFormat;
		highlightingRules.append(rule);
	}

	macroFormat.setForeground(QColor("#00E5FF"));
	rule.pattern = QRegularExpression("#[a-zA-Z]+");
	rule.format = macroFormat;
	highlightingRules.append(rule);

	stringFormat.setForeground(QColor("#E2E8F0"));
	rule.pattern = QRegularExpression("\".*\"");
	rule.format = stringFormat;
	highlightingRules.append(rule);

	commentFormat.setForeground(QColor("#64748B"));
	rule.pattern = QRegularExpression("//[^\n]*");
	rule.format = commentFormat;
	highlightingRules.append(rule);
}

void CComplianceHighlighter::highlightBlock(const QString &text)
{
	for (const HighlightingRule &rule : highlightingRules) {
		QRegularExpressionMatchIterator matchIterator = rule.pattern.globalMatch(text);
		while (matchIterator.hasNext()) {
			QRegularExpressionMatch match = matchIterator.next();
			setFormat(match.capturedStart(), match.capturedLength(), rule.format);
		}
	}
}


CodeEditor::CodeEditor(QWidget *parent) : QPlainTextEdit(parent)
{
	lineNumberArea = new LineNumberArea(this);
	connect(this, &CodeEditor::blockCountChanged, this, &CodeEditor::updateLineNumberAreaWidth);
	connect(this, &CodeEditor::updateRequest, this, &CodeEditor::updateLineNumberArea);
	connect(this, &CodeEditor::cursorPositionChanged, this, &CodeEditor::highlightCurrentLine);
	updateLineNumberAreaWidth(0); highlightCurrentLine();

	new CComplianceHighlighter(this->document());
}

int CodeEditor::lineNumberAreaWidth() { int digits = 1; int max = qMax(1, blockCount()); while (max >= 10) { max /= 10; digits++; } return 3 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits; }
void CodeEditor::updateLineNumberAreaWidth(int) { setViewportMargins(lineNumberAreaWidth(), 0, 0, 0); }
void CodeEditor::updateLineNumberArea(const QRect &rect, int dy) { if (dy) lineNumberArea->scroll(0, dy); else lineNumberArea->update(0, rect.y(), lineNumberArea->width(), rect.height()); if (rect.contains(viewport()->rect())) updateLineNumberAreaWidth(0); }
void CodeEditor::resizeEvent(QResizeEvent *e) { QPlainTextEdit::resizeEvent(e); QRect cr = contentsRect(); lineNumberArea->setGeometry(QRect(cr.left(), cr.top(), lineNumberAreaWidth(), cr.height())); }
void CodeEditor::highlightCurrentLine() { QList<QTextEdit::ExtraSelection> extraSelections; if (!isReadOnly()) { QTextEdit::ExtraSelection selection; selection.format.setBackground(QColor("#2A2D36")); selection.format.setProperty(QTextFormat::FullWidthSelection, true); selection.cursor = textCursor(); selection.cursor.clearSelection(); extraSelections.append(selection); } setExtraSelections(extraSelections); }
void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent *event) { QPainter painter(lineNumberArea); painter.fillRect(event->rect(), QColor("#25252D")); QTextBlock block = firstVisibleBlock(); int blockNumber = block.blockNumber(); int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top()); int bottom = top + qRound(blockBoundingRect(block).height()); while (block.isValid() && top <= event->rect().bottom()) { if (block.isVisible() && bottom >= event->rect().top()) { painter.setPen(QColor("#00E5FF")); painter.drawText(0, top, lineNumberArea->width() - 5, fontMetrics().height(), Qt::AlignRight, QString::number(blockNumber + 1)); } block = block.next(); top = bottom; bottom = top + qRound(blockBoundingRect(block).height()); blockNumber++; } }

// ============================================================================
// EMBEDDED FLASHTARGET & SFRTREE WORKBENCH IMPLEMENTATION
// ============================================================================
MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
	QWidget *central = new QWidget();
	QVBoxLayout *mainLayout = new QVBoxLayout();
	
	// Create horizontal splitting dividers to arrange panels side-by-side
	QSplitter *workspaceSplitter = new QSplitter(Qt::Horizontal);
	
	// Left Workspace Cluster (Editor Frame)
	QWidget *leftContainer = new QWidget();
	QVBoxLayout *leftLayout = new QVBoxLayout(leftContainer);
	leftLayout->setContentsMargins(0, 0, 0, 0);
	
	editor = new CodeEditor();
	editor->setPlaceholderText("Write your C/C++ source code or bare-metal firmware here...");
	leftLayout->addWidget(editor);
	
	// NEW: Right Workspace Cluster (SfrTree View panel map)
	QWidget *rightContainer = new QWidget();
	QVBoxLayout *rightLayout = new QVBoxLayout(rightContainer);
	rightLayout->setContentsMargins(0, 0, 0, 0);
	
	QLabel *sfrPanelTitle = new QLabel("🗂️ SFR Silicon Register Map Tracker");
	sfrTreeWidget = new QTreeWidget();
	sfrTreeWidget->setColumnCount(2);
	sfrTreeWidget->setHeaderLabels(QStringList() << "Peripheral / Register" << "Value / Bits");
	sfrTreeWidget->setColumnWidth(0, 180);
	
	rightLayout->addWidget(sfrPanelTitle);
	rightLayout->addWidget(sfrTreeWidget);
	
	// Lock widgets into the primary horizontal interface splitter
	workspaceSplitter->addWidget(leftContainer);
	workspaceSplitter->addWidget(rightContainer);
	workspaceSplitter->setStretchFactor(0, 3); // Grants more screen room to the code entry field
	workspaceSplitter->setStretchFactor(1, 1);
	
	QHBoxLayout *styleLayout = new QHBoxLayout();
	QLabel *styleLabel = new QLabel("🎨 Select Code Compliance Style: ");
	styleSelector = new QComboBox();
	styleSelector->addItem("Linux Kernel");
	styleSelector->addItem("Google C++ Style");
	styleSelector->addItem("LLVM Style");
	styleLayout->addWidget(styleLabel);
	styleLayout->addWidget(styleSelector);
	styleLayout->addStretch();
	
	// NEW: Setup expanded horizontal button row adding Flash Target controls
	QHBoxLayout *btnLayout = new QHBoxLayout();
	desktopAnalyzeBtn = new QPushButton("💻 Run Desktop C++ Engine");
	embeddedBuildBtn = new QPushButton("🛡️ Build ARM Firmware");
	flashHardwareBtn = new QPushButton("🚀 Flash Target Hardware");
	
	btnLayout->addWidget(desktopAnalyzeBtn);
	btnLayout->addWidget(embeddedBuildBtn);
	btnLayout->addWidget(flashHardwareBtn);
	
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
	
	mainLayout->addWidget(workspaceSplitter, 3);
	mainLayout->addLayout(styleLayout);
	mainLayout->addLayout(btnLayout);
	mainLayout->addWidget(tabsContainer, 2);
	
	central->setLayout(mainLayout);
	setCentralWidget(central);
	
	// ============================================================================
	// NATIVE STYLESHEET UPDATES INCORPORATING TREE WIDGET THEMES
	// ============================================================================
	QString globalStyle = 
		"QMainWindow { background-color: #121214; }"
		"QLabel { color: #FFFFFF; font-weight: bold; font-family: 'Segoe UI'; }"
		"QComboBox { background-color: #25252D; color: #FFFFFF; border: 1px solid #3A3A4A; padding: 4px; border-radius: 4px; min-width: 120px; }"
		"QComboBox::drop-down { border: none; }"
		
		// Button configurations matching specific object overrides
		"QPushButton#desktopAnalyzeBtn { background-color: #2A3A4A; color: #FFFFFF; font-weight: bold; border-radius: 4px; padding: 8px; border: 1px solid #3E4E5E; }"
		"QPushButton#desktopAnalyzeBtn::hover { background-color: #3A4A5A; border-color: #00E5FF; }"
		
		"QPushButton#embeddedBuildBtn { background-color: #1E4620; color: #FFFFFF; font-weight: bold; border-radius: 4px; padding: 8px; border: 1px solid #2E5630; }"
		"QPushButton#embeddedBuildBtn::hover { background-color: #2E5630; border-color: #00FF66; }"
		
		// Glowing orange aesthetic styling for the new flash hardware programmer button
		"QPushButton#flashHardwareBtn { background-color: #4A2E1A; color: #FFFFFF; font-weight: bold; border-radius: 4px; padding: 8px; border: 1px solid #5E3E2E; }"
		"QPushButton#flashHardwareBtn::hover { background-color: #5E3E2E; border-color: #FF9900; }"
		"QPushButton#flashHardwareBtn:pressed { background-color: #2A1A0F; }"
		
		// Viewports and tree styling rules
		"QPlainTextEdit, QTextEdit, QTreeWidget { background-color: #1E1E24; color: #D4D4D8; border: 1px solid #2D2D3A; border-radius: 4px; font-family: 'Consolas', 'Monospace'; font-size: 10pt; }"
		"QHeaderView::section { background-color: #25252D; color: #00E5FF; font-weight: bold; border: 1px solid #2D2D3A; padding: 4px; }"
		"QTreeWidget::item:hover { background-color: #2D2D3A; color: #FFFFFF; }"
		"QTreeWidget::item:selected { background-color: #3E4E5E; color: #00E5FF; }"
		
		"QTabWidget::pane { border: 1px solid #2D2D3A; background-color: #1E1E24; top: -1px; }"
		"QTabBar::tab { background-color: #25252D; color: #8A8A9A; border: 1px solid #2D2D3A; padding: 6px 12px; font-weight: bold; }"
		"QTabBar::tab:selected { background-color: #1E1E24; color: #00E5FF; border-top: 2px solid #00E5FF; }";
	
	desktopAnalyzeBtn->setObjectName("desktopAnalyzeBtn");
	embeddedBuildBtn->setObjectName("embeddedBuildBtn");
	flashHardwareBtn->setObjectName("flashHardwareBtn");
	this->setStyleSheet(globalStyle);

	connect(desktopAnalyzeBtn, &QPushButton::clicked, this, &MainWindow::runDesktopAnalysis);
	connect(embeddedBuildBtn, &QPushButton::clicked, this, &MainWindow::runEmbeddedBuild);
	connect(flashHardwareBtn, &QPushButton::clicked, this, &MainWindow::executeFlashTarget);
	
	populateMockSfrTree(); // Seed the register view pane data variables on startup
}

void MainWindow::populateMockSfrTree()
{
	sfrTreeWidget->clear();
	
	// Peripheral Group 1: General Purpose Input Output Port A (GPIOA)
	QTreeWidgetItem *gpioaNode = new QTreeWidgetItem(sfrTreeWidget, QStringList() << "⚙️ GPIOA" << "Base: 0x40020000");
	new QTreeWidgetItem(gpioaNode, QStringList() << "  MODER (Mode Reg)" << "0x000000A8 [INPUT/ALT]");
	new QTreeWidgetItem(gpioaNode, QStringList() << "  ODR (Output Data)" << "0x00000000 [LOW]");
	new QTreeWidgetItem(gpioaNode, QStringList() << "  IDR (Input Data)" << "0x00001A02 [HIGH/LOW]");

	// Peripheral Group 2: Universal Asynchronous Receiver Transmitter (USART1)
	QTreeWidgetItem *usartNode = new QTreeWidgetItem(sfrTreeWidget, QStringList() << "📡 USART1" << "Base: 0x40011000");
	new QTreeWidgetItem(usartNode, QStringList() << "  CR1 (Control 1)" << "0x0000200C [RX/TX_EN]");
	new QTreeWidgetItem(usartNode, QStringList() << "  BRR (Baud Rate)" << "0x000000EA [115200bps]");
	new QTreeWidgetItem(usartNode, QStringList() << "  SR (Status Reg)" << "0x00000020 [TXE_EMPTY]");
	
	sfrTreeWidget->expandAll();
}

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

void MainWindow::runEmbeddedBuild()
{
	QString rawCode = editor->toPlainText();
	if (rawCode.trimmed().isEmpty()) {
		return;
	}

	// Shift UI focus directly to the ARM Assembly Tab and set processing status text
	tabsContainer->setCurrentIndex(3); 
	outputSyntax->setText("Compiling freestanding firmware buffers...");
	outputDisassembly->setText("Invoking arm-none-eabi-objdump toolchain engine...");
	outputHexDump->setText("Invoking arm-none-eabi-objcopy ihex engine...");
	outputMemoryMap->setText("Invoking allocation size checking diagnostics...");

	// Enforce inline Linux/Zephyr kernel style compliance code-formatting rules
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

	// Invoke the bare-metal Cross-Compiler (G++)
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

    	// Core Linker Pass (LD)
	QProcess ldProcess;
	QStringList ldArgs; 
	ldArgs << "-nostdlib" << objectPath << "-o" << elfPath;
	ldProcess.start("arm-none-eabi-ld", ldArgs); 
	if (!ldProcess.waitForFinished(2000) || ldProcess.exitCode() != 0) {
		tabsContainer->setCurrentIndex(1);
		outputSyntax->setText("❌ Linker Error:\n" + QString::fromUtf8(ldProcess.readAllStandardError()));
		return;
	}

	// Generate Low-Level Machine Disassembly Output
	QProcess objdumpProcess;
	objdumpProcess.start("arm-none-eabi-objdump", QStringList() << "-S" << "-d" << elfPath);
	if (objdumpProcess.waitForFinished(2000)) {
		outputDisassembly->setText(QString::fromUtf8(objdumpProcess.readAllStandardOutput()));
	}

		// Generate Hexadecimal Intel Binary Record Image in /tmp (avoids /mnt/c NTFS file locks)
	QString hexPath = "/tmp/embedai_firmware.hex";
	QFile::remove(hexPath);

	QProcess objcopyHexProcess;
	objcopyHexProcess.start("arm-none-eabi-objcopy", QStringList() << "-O" << "ihex" << elfPath << hexPath);
	if (!objcopyHexProcess.waitForFinished(3000)) {
		outputHexDump->setText("❌ objcopy timed out: " + objcopyHexProcess.errorString());
	} else if (objcopyHexProcess.exitCode() != 0) {
		outputHexDump->setText("❌ objcopy failed (code " + QString::number(objcopyHexProcess.exitCode()) + "):\n" +
		                      QString::fromUtf8(objcopyHexProcess.readAllStandardError()));
	} else {
		QFile hexFile(hexPath);
		if (hexFile.open(QIODevice::ReadOnly)) {
			QByteArray rawHex = hexFile.readAll();
			hexFile.close();
			if (rawHex.isEmpty()) {
				outputHexDump->setText("⚠️ firmware.hex was created (0 bytes). Check that your code defines a non-static function.");
			} else {
				outputHexDump->setText(QString::fromLatin1(rawHex));
			}
		} else {
			outputHexDump->setText("❌ Failed to open " + hexPath + ": " + hexFile.errorString());
		}
	}



	// Extract ELF Section Headers Table
	QProcess readelfProcess;
	readelfProcess.start("arm-none-eabi-readelf", QStringList() << "-S" << elfPath);
	QString memoryProfileMap = "";
	if (readelfProcess.waitForFinished(2000)) {
		memoryProfileMap += "=== NATIVE ELF SECTION HEADER TABLE ===\n";
		memoryProfileMap += QString::fromUtf8(readelfProcess.readAllStandardOutput()) + "\n";
	}

	// Compute Flash Allocation Footprint Footprint Tally
	QProcess sizeProcess;
	sizeProcess.start("arm-none-eabi-size", QStringList() << elfPath);
	if (sizeProcess.waitForFinished(2000)) {
		memoryProfileMap += "=== HARDWARE STORAGE ALLOCATION BLOCK SIZE CHECK ===\n";
		memoryProfileMap += QString::fromUtf8(sizeProcess.readAllStandardOutput());
	}
	
	outputMemoryMap->setText(memoryProfileMap);
	outputSyntax->setText("✅ Embedded firmware compilation pass complete. Binary footprints extracted successfully.");
}

void MainWindow::executeFlashTarget()
{
	QString appDirPath = QCoreApplication::applicationDirPath();
	QString elfPath = appDirPath + "/firmware.elf";
	
	if (!QFile::exists(elfPath)) {
		tabsContainer->setCurrentIndex(1);
		outputSyntax->setText("❌ Flash Programming Failure: Target binary not found!");
		return;
	}

	tabsContainer->setCurrentIndex(1); 
	outputSyntax->setText("🚀 Connecting to USB Hardware Debug Probe with Clone Bypass Enabled...");

	QProcess flashProcess;
	QString flashExe = "openocd";
	QStringList flashArgs;
	
	// FIXED: Injected explicit adapter overrides to force connection stability on third-party ST-Link clones
	flashArgs << "-f" << "interface/stlink.cfg" 
	          << "-c" << "transport select hla_swd"
	          << "-f" << "target/stm32f4x.cfg"  
	          << "-c" << "adapter speed 1000" // Dropped speed from 2000kHz to 1000kHz to stabilize noisy jumper lines
	          << "-c" << "program " + elfPath + " verify reset exit";
	
	flashProcess.start(flashExe, flashArgs);
	
	if (flashProcess.waitForStarted(1500)) {
		if (flashProcess.waitForFinished(6000)) {
			QString stderrLogs = QString::fromUtf8(flashProcess.readAllStandardError());
			
			if (flashProcess.exitCode() == 0) {
				outputSyntax->setText("⚡ <b>[FLASHTARGET SUCCESS]:</b> In-System Programming Complete!<br>"
				                      "The compiler image has been successfully burned onto the target flash sectors and the device reset.");
				QTreeWidgetItem *gpioa = sfrTreeWidget->topLevelItem(0);
				if (gpioa) gpioa->child(1)->setText(1, "0x000000FF [HIGH] ✨ (Live Reset)");
			} else {
				outputSyntax->setText("❌ <b>OpenOCD Hardware Flash Failure (Exit Code " + QString::number(flashProcess.exitCode()) + "):</b><br>"
				                      "<pre>" + stderrLogs + "</pre><br>"
				                      "💡 <b>Troubleshooting Tip:</b> You are experiencing a physical connection breakdown! "
				                      "1. Verify that your SWD jumper wires (SWDIO/SWCLK/GND) match the chip pinout.<br>"
				                      "2. Make sure the board is independently powered via its USB power cable.<br>"
				                      "3. Run <code>lsusb</code> in your bash terminal to verify if Linux detects your ST-Link hardware device node.");
			}
		} else {
			flashProcess.terminate();
			outputSyntax->setText("❌ <b>Flash Programmer Timeout:</b> The hardware interface probe failed to respond.");
		}
	}
}
