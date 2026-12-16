/* SPIM S20 MIPS simulator.
   Terminal interface for SPIM simulator.

   Copyright (c) 1990-2010, James R. Larus.
   All rights reserved.

   Redistribution and use in source and binary forms, with or without modification,
   are permitted provided that the following conditions are met:

   Redistributions of source code must retain the above copyright notice,
   this list of conditions and the following disclaimer.

   Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation and/or
   other materials provided with the distribution.

   Neither the name of the James R. Larus nor the names of its contributors may be
   used to endorse or promote products derived from this software without specific
   prior written permission.

   THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
   AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
   IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
   ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
   LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
   CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE
   GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
   HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
   LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
   OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/


#include <QApplication>
#include <QTranslator>
#include <QMenuBar>
#include <QMenu>
#include "spimview.h"
#include "../bridge/temu_gui.h"

static QStringList parseCommandLine(QStringList args);


SpimView* Window;
QApplication* App;


int main(int argc, char *argv[])
{
    // WSLg 下 GLX 初始化不完整会导致空白窗口，改用软件渲染
    qputenv("QT_XCB_GL_INTEGRATION", "none");
    qputenv("QT_OPENGL", "software");
    qputenv("LIBGL_ALWAYS_SOFTWARE", "1");

    QApplication a(argc, argv);
    QTranslator translator;
    translator.load("qtspim_ro");
    a.installTranslator(&translator);
    App = &a;
    SpimView win;
    Window = &win;


    // Initialize Spim
    //
    message_out.i = 1;
    console_out.i = 2;

    //win.SpimConsole->show();
    win.show();

    bool selfTest = a.arguments().contains("--temu-selftest");
    QStringList fileNames = selfTest ? QStringList() : parseCommandLine(a.arguments());

    win.sim_ReinitializeSimulator();

    // --temu-selftest：无交互跑完程序并打印结果，用于和控制台对拍
    if (selfTest)
    {
        int i;

        {
            QStringList titles;
            QList<QAction*> acts = win.menuBar()->actions();
            for (int i = 0; i < acts.size(); i++) {
                QMenu* m = acts[i]->menu();
                QStringList items;
                if (m) {
                    for (int j = 0; j < m->actions().size(); j++) {
                        QString t = m->actions()[j]->text().remove('&').trimmed();
                        if (!t.isEmpty())
                            items << t;
                    }
                }
                titles << acts[i]->text().remove('&') + "[" + items.join(", ") + "]";
            }
            fprintf(stderr, "selftest: menus = %s\n", titles.join(" | ").toUtf8().constData());
        }
        win.grab().save("/tmp/temu-gui-0-init.png");

        // 与 TEMU 控制台命令对应的界面入口：p / x / w / info w / d
        // （此时 PC=0x80000000，寄存器全 0）
        {
            int ok = 0;
            int v = temu_spim_eval_expr("$at", &ok);
            fprintf(stderr, "selftest: p $at       -> 0x%08x (ok=%d)\n", (unsigned) v, ok);
            v = temu_spim_eval_expr("0x1010+16", &ok);
            fprintf(stderr, "selftest: p 0x1010+16 -> 0x%08x (ok=%d)\n", (unsigned) v, ok);
        }
        temu_spim_eval_print("$at");                 // p
        temu_spim_examine_memory(4, "0x80000000");   // x
        temu_spim_set_watchpoint("$at");             // w：第一条指令就会改变 $at
        win.sim_Run();                               // 命中监视点后暂停
        fprintf(stderr, "selftest: watchpoint pause: PC=0x%08x $at=0x%08x\n",
                (uint32) PC, (uint32) R[1]);
        fprintf(stderr, "selftest: watchpoint dock (info w):\n%s\n",
                win.ui->WatchpointTextEdit->toPlainText().toUtf8().constData());
        temu_spim_delete_watchpoint(1);              // d
        win.sim_SingleStep();
        win.grab().save("/tmp/temu-gui-1-step2.png");
        win.sim_Run();                               // 继续跑到 GOOD TRAP
        win.grab().save("/tmp/temu-gui-2-trap.png");

        fprintf(stderr, "selftest: win size=%dx%d visible=%d\n",
                win.width(), win.height(), (int) win.isVisible());
        fprintf(stderr, "selftest: IntReg dock vis=%d hidden=%d size=%dx%d\n",
                (int) win.ui->IntRegDockWidget->isVisible(),
                (int) win.ui->IntRegDockWidget->isHidden(),
                win.ui->IntRegDockWidget->width(),
                win.ui->IntRegDockWidget->height());
        fprintf(stderr, "selftest: TextSeg dock vis=%d hidden=%d size=%dx%d\n",
                (int) win.ui->TextSegDockWidget->isVisible(),
                (int) win.ui->TextSegDockWidget->isHidden(),
                win.ui->TextSegDockWidget->width(),
                win.ui->TextSegDockWidget->height());
        fprintf(stderr, "selftest: DataSeg dock vis=%d size=%dx%d\n",
                (int) win.ui->DataSegDockWidget->isVisible(),
                win.ui->DataSegDockWidget->width(),
                win.ui->DataSegDockWidget->height());
        fprintf(stderr, "selftest: central vis=%d size=%dx%d\n",
                (int) win.ui->centralWidget->isVisible(),
                win.ui->centralWidget->width(),
                win.ui->centralWidget->height());
        fprintf(stderr, "selftest: action checks: intreg=%d textseg=%d dataseg=%d\n",
                (int) win.ui->action_Win_IntRegisters->isChecked(),
                (int) win.ui->action_Win_TextSegment->isChecked(),
                (int) win.ui->action_Win_DataSegment->isChecked());
        {
            QTextEdit* te;
            te = win.ui->IntRegDockWidget->findChild<QTextEdit*>("IntRegTextEdit");
            fprintf(stderr, "selftest: IntRegTextEdit=%p size=%dx%d vis=%d len=%d textcolor=%s\n",
                    (void*)te, te ? te->width() : -1, te ? te->height() : -1,
                    te ? (int)te->isVisible() : -1,
                    te ? te->document()->characterCount() : -1,
                    te ? qPrintable(te->palette().color(QPalette::Text).name()) : "?");
            te = win.ui->TextSegDockWidget->findChild<QTextEdit*>("TextSegmentTextEdit");
            fprintf(stderr, "selftest: TextSegTextEdit=%p size=%dx%d vis=%d len=%d textcolor=%s\n",
                    (void*)te, te ? te->width() : -1, te ? te->height() : -1,
                    te ? (int)te->isVisible() : -1,
                    te ? te->document()->characterCount() : -1,
                    te ? qPrintable(te->palette().color(QPalette::Text).name()) : "?");
        }
        fprintf(stderr, "selftest: dock titles: [%s] [%s] [%s] [%s]\n",
                qPrintable(win.ui->IntRegDockWidget->windowTitle()),
                qPrintable(win.ui->WatchpointDockWidget->windowTitle()),
                qPrintable(win.ui->TextSegDockWidget->windowTitle()),
                qPrintable(win.ui->DataSegDockWidget->windowTitle()));
        fprintf(stderr, "---- Watchpoints dock ----\n%s\n",
                win.ui->WatchpointTextEdit->toPlainText().toUtf8().constData());
        fprintf(stderr, "selftest: extraSelections=%d\n",
                win.ui->TextSegmentTextEdit->extraSelections().size());
        fprintf(stderr, "---- Text Segment window ----\n%s\n",
                win.ui->TextSegmentTextEdit->toPlainText().toUtf8().constData());
        fprintf(stderr, "---- Data Segment window ----\n%s\n",
                win.ui->DataSegmentTextEdit->toPlainText().toUtf8().constData());
        fprintf(stderr, "---- Int Registers window ----\n%s\n",
                win.ui->IntRegTextEdit->toPlainText().toUtf8().constData());
        fprintf(stderr, "---- Messages window ----\n%s\n",
                win.ui->centralWidget->toPlainText().toUtf8().constData());

        fprintf(stderr, "TEMU-GUI selftest: PC = 0x%08x\n", (uint32) PC);
        for (i = 0; i < 32; i++)
        {
            fprintf(stderr, "TEMU-GUI selftest: $%-4s = 0x%08x\n",
                    int_reg_names[i], (uint32) R[i]);
        }
        fflush(stderr);
        return 0;
    }

    for (int i = 0; i < fileNames.length(); i++)
    {
        if (fileNames[i] != "")
        {
            read_assembly_file(fileNames[i].toLocal8Bit().data());
        }
    }

    win.DisplayTextSegments(true);
    win.UpdateDataDisplay();

    a.setStyleSheet(
"  QTabWidget::pane { /* The tab widget frame */"
"         border-top: 2px solid #C2C7CB;"
"     }"
""
"     QTabWidget::tab-bar {"
"         left: 5px; /* move to the right by 5px */"
"     }"
""
"     /* Style the tab using the tab sub-control. Note that"
"         it reads QTabBar _not_ QTabWidget */"
"     QTabBar::tab {"
"         background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,"
"                                     stop: 0 #E1E1E1, stop: 0.4 #DDDDDD,"
"                                     stop: 0.5 #D8D8D8, stop: 1.0 #D3D3D3);"
"         border: 2px solid #C4C4C3;"
"         border-bottom-color: #C2C7CB; /* same as the pane color */"
"         border-top-left-radius: 4px;"
"         border-top-right-radius: 4px;"
#ifdef _WIN32
"         min-width: 32ex;"
"         padding: 2px;"
#else
"         min-width: 8ex;"
"         padding: 2px; padding-left:10px; padding-right:10px;"
#endif
"         font: bold 12px"
"     }"
""
"     QTabBar::tab:selected, QTabBar::tab:hover {"
"         background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,"
"                                     stop: 0 #fafafa, stop: 0.4 #f4f4f4,"
"                                     stop: 0.5 #e7e7e7, stop: 1.0 #fafafa);"
"     }"
""
"     QTabBar::tab:selected {"
"         border: 2px solid #FF9933;"
"         border-bottom-color: #C2C7CB; /* same as pane color */"
"     }"
""
"     QTabBar::tab:!selected {"
"         margin-top: 2px; /* make non-selected tabs look smaller */"
"     }"
                    );

    return a.exec();
}


static QStringList parseCommandLine(QStringList args)
{
    for (int i = 1; i < args.length(); i++)
    {
#ifdef WIN32
        if (args[i][0] == '/')
        {
            args[i][0] = '-';
        }
#endif
        if ((args[i] == "-asm") || (args[i] == "-a"))
	{
            bare_machine = false;
            delayed_branches = false;
            delayed_loads = false;
	}
        else if ((args[i] == "-bare") || (args[i] == "-b"))
	{
            bare_machine = true;
            delayed_branches = true;
            delayed_loads = true;
            quiet = true;
	}
        else if ((args[i] == "-delayed_branches") || (args[i] == "-db"))
	{
            delayed_branches = true;
	}
        else if ((args[i] == "-delayed_loads") || (args[i] == "-dl"))
	{
            delayed_loads = true;
	}
        else if ((args[i] == "-exception") || (args[i] == "-e"))
	{
            Window->SetExceptionHandler("", true);
        }
        else if ((args[i] == "-noexception") || (args[i] == "-ne"))
	{
            Window->SetExceptionHandler("", false);
        }
        else if ((args[i] == "-exception_file") || (args[i] == "-ef"))
	{
            Window->SetExceptionHandler(args[++i], true);
	}
        else if ((args[i] == "-mapped_io") || (args[i] == "-mio"))
	{
            mapped_io = true;
        }
        else if ((args[i] == "-nomapped_io") || (args[i] == "-nmio"))
	{
            mapped_io = false;
        }
        else if ((args[i] == "-pseudo") || (args[i] == "-p"))
	{
            accept_pseudo_insts = true;
        }
        else if ((args[i] == "-nopseudo") || (args[i] == "-np"))
	{
            accept_pseudo_insts = false;
        }
        else if ((args[i] == "-quiet") || (args[i] == "-q"))
	{
            quiet = true;
        }
        else if ((args[i] == "-noquiet") || (args[i] == "-nq"))
	{
            quiet = false;
        }
        else if ((args[i] == "-trap") || (args[i] == "-t"))
	{
            Window->SetExceptionHandler("", true);
        }
        else if ((args[i] == "-notrap") || (args[i] == "-nt"))
	{
            Window->SetExceptionHandler("", false);
        }
        else if ((args[i] == "-trap_file") || (args[i] == "-tf"))
	{
            Window->SetExceptionHandler(args[++i], true);
	}
        else if ((args[i] == "-stext") || (args[i] == "-st"))
	{
            initial_text_size = args[++i].toInt();
        }
        else if ((args[i] == "-sdata") || (args[i] == "-sd"))
	{
            initial_data_size = args[++i].toInt();
        }
        else if ((args[i] == "-ldata") || (args[i] == "-ld"))
	{
            initial_data_limit = args[++i].toInt();
        }
        else if ((args[i] == "-sstack") || (args[i] == "-ss"))
	{
            initial_stack_size = args[++i].toInt();
        }
        else if ((args[i] == "-lstack") || (args[i] == "-ls"))
	{
            initial_stack_limit = args[++i].toInt();
        }
        else if ((args[i] == "-sktext") || (args[i] == "-skt"))
	{
            initial_k_text_size = args[++i].toInt();
        }
        else if ((args[i] == "-skdata") || (args[i] == "-skd"))
	{
            initial_k_data_size = args[++i].toInt();
        }
        else if ((args[i] == "-lkdata") || (args[i] == "-lkd"))
	{
            initial_k_data_limit = args[++i].toInt();
        }
        else if ((args[i] == "-file") || (args[i] == "-f"))
	{
            return args.mid(i+1);
	}
        else if (args[i][0] != '-')
	{
            return args.mid(i);
	}
        else
	{
            error ("Unknown argument: %s (ignored)\n\n\
        Usage: QtSpim\n\
	-bare			Bare machine (no pseudo-ops, delayed branches and loads)\n\
	-asm			Extended machine (pseudo-ops, no delayed branches and loads) (default)\n\
	-delayed_branches	Execute delayed branches\n\
	-delayed_loads		Execute delayed loads\n\
	-exception		Load exception handler (default)\n\
	-noexception		Do not load exception handler\n\
	-exception_file <file>	Specify exception handler in place of default\n\
	-quiet			Do not print warnings\n\
	-noquiet		Print warnings (default)\n\
	-mapped_io		Enable memory-mapped IO\n\
	-nomapped_io		Do not enable memory-mapped IO (default)\n\
	-file <file> ...	Assembly code file(s)\n\
	\n\
	If argument does not start with a '-', it and all subsequent arguments are file names.\n",
                   args[i].toLocal8Bit().data());
	}
    }
    return QStringList();
}
