#include "MainWindow.h"
#include "renderer/D3D11Viewport.h"

#include <QDockWidget>
#include <QTreeWidget>
#include <QPlainTextEdit>
#include <QMenuBar>
#include <QStatusBar>
#include <QWidget>
#include <QVBoxLayout>
#include <QLabel>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    setWindowTitle("MorphCube Engine 0.1");
    resize(1440, 900);
    setDockNestingEnabled(true);

    viewport_ = new D3D11Viewport;
    QWidget* viewportContainer = QWidget::createWindowContainer(viewport_, this);
    viewportContainer->setMinimumSize(480, 320);
    setCentralWidget(viewportContainer);

    createSceneDock();
    createInspectorDock();
    createOutputDock();
    createMenus();

    statusBar()->showMessage("Ready | Direct3D 11 viewport");
}

void MainWindow::createSceneDock()
{
    auto* dock = new QDockWidget("Scene", this);
    sceneTree_ = new QTreeWidget(dock);
    sceneTree_->setHeaderHidden(true);
    auto* root = new QTreeWidgetItem(sceneTree_, {"Scene"});
    new QTreeWidgetItem(root, {"Camera"});
    new QTreeWidgetItem(root, {"Directional Light"});
    root->setExpanded(true);
    dock->setWidget(sceneTree_);
    addDockWidget(Qt::LeftDockWidgetArea, dock);
}

void MainWindow::createInspectorDock()
{
    auto* dock = new QDockWidget("Inspector", this);
    inspector_ = new QPlainTextEdit(dock);
    inspector_->setReadOnly(true);
    inspector_->setPlainText(
        "No object selected\n\n"
        "Transform\n"
        "  Position: 0, 0, 0\n"
        "  Rotation: 0, 0, 0\n"
        "  Scale:    1, 1, 1\n\n"
        "Morph Targets\n"
        "  No model loaded");
    dock->setWidget(inspector_);
    addDockWidget(Qt::RightDockWidgetArea, dock);
}

void MainWindow::createOutputDock()
{
    auto* dock = new QDockWidget("Output", this);
    output_ = new QPlainTextEdit(dock);
    output_->setReadOnly(true);
    output_->setMaximumBlockCount(1000);
    output_->appendPlainText("MorphCube Engine 0.1 initialized.");
    output_->appendPlainText("Direct3D 11 viewport will initialize when shown.");
    dock->setWidget(output_);
    addDockWidget(Qt::BottomDockWidgetArea, dock);
}

void MainWindow::createMenus()
{
    auto* fileMenu = menuBar()->addMenu("&File");
    fileMenu->addAction("New Scene");
    fileMenu->addAction("Open Project...");
    fileMenu->addSeparator();
    fileMenu->addAction("Exit", this, &QWidget::close);

    auto* viewMenu = menuBar()->addMenu("&View");
    viewMenu->addAction("Scene");
    viewMenu->addAction("Inspector");
    viewMenu->addAction("Output");

    auto* helpMenu = menuBar()->addMenu("&Help");
    helpMenu->addAction("About MorphCube", this, [this] {
        statusBar()->showMessage("MorphCube Engine 0.1 | C++20 / Qt 6 / Direct3D 11", 5000);
    });
}
