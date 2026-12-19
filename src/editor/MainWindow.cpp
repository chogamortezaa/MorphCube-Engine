#include "MainWindow.h"
#include "renderer/IrrlichtViewport.h"

#include <QDockWidget>
#include <QTreeWidget>
#include <QPlainTextEdit>
#include <QMenuBar>
#include <QStatusBar>
#include <QWidget>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    setWindowTitle("MorphCube Engine 0.2");
    resize(1440, 900);
    setDockNestingEnabled(true);

    viewport_ = new IrrlichtViewport(this);
    viewport_->setMinimumSize(480, 320);
    setCentralWidget(viewport_);

    createSceneDock();
    createInspectorDock();
    createOutputDock();
    createMenus();

    connect(sceneTree_, &QTreeWidget::currentItemChanged, this,
            [this](QTreeWidgetItem* current, QTreeWidgetItem*) {
                updateInspector(current);
            });

    sceneTree_->setCurrentItem(cubeItem_);

    statusBar()->showMessage("Ready | Irrlicht 1.9 / OpenGL");
}

void MainWindow::createSceneDock()
{
    auto* dock = new QDockWidget("Scene", this);
    sceneTree_ = new QTreeWidget(dock);
    sceneTree_->setHeaderHidden(true);

    auto* root = new QTreeWidgetItem(sceneTree_, {"Scene"});
    new QTreeWidgetItem(root, {"Camera"});
    new QTreeWidgetItem(root, {"Directional Light"});
    cubeItem_ = new QTreeWidgetItem(root, {"Cube"});

    root->setExpanded(true);
    dock->setWidget(sceneTree_);
    addDockWidget(Qt::LeftDockWidgetArea, dock);
}

void MainWindow::createInspectorDock()
{
    auto* dock = new QDockWidget("Inspector", this);
    inspector_ = new QPlainTextEdit(dock);
    inspector_->setReadOnly(true);
    inspector_->setPlainText("Select an object in the Scene panel.");
    dock->setWidget(inspector_);
    addDockWidget(Qt::RightDockWidgetArea, dock);
}

void MainWindow::createOutputDock()
{
    auto* dock = new QDockWidget("Output", this);
    output_ = new QPlainTextEdit(dock);
    output_->setReadOnly(true);
    output_->setMaximumBlockCount(1000);
    output_->appendPlainText("MorphCube Engine 0.2 initialized.");
    output_->appendPlainText("Irrlicht 1.9 / OpenGL viewport will initialize when shown.");
    output_->appendPlainText("Camera: right-click or middle-click and drag to orbit; mouse wheel to zoom.");
    dock->setWidget(output_);
    addDockWidget(Qt::BottomDockWidgetArea, dock);
}

void MainWindow::updateInspector(QTreeWidgetItem* item)
{
    if (!item) {
        inspector_->setPlainText("No object selected.");
        viewport_->setCubeSelected(false);
        return;
    }

    const QString name = item->text(0);
    const bool isCube = name == "Cube";
    viewport_->setCubeSelected(isCube);

    if (isCube) {
        inspector_->setPlainText(
            "Cube (Test Object)\n\n"
            "Transform\n"
            "  Position: 0.0, 0.75, 0.0\n"
            "  Rotation: 0.0, 0.0, 0.0\n"
            "  Scale:    1.0, 1.0, 1.0\n\n"
            "Renderer\n"
            "  Irrlicht Scene Node\n"
            "  Material: Default\n\n"
            "Morph Targets\n"
            "  No model loaded");
    } else if (name == "Camera") {
        inspector_->setPlainText(
            "Camera\n\n"
            "Type: Editor Orbit Camera\n"
            "Controls\n"
            "  Right/Middle Drag: Orbit\n"
            "  Mouse Wheel: Zoom");
    } else if (name == "Directional Light") {
        inspector_->setPlainText(
            "Directional Light\n\n"
            "Type: Scene placeholder\n"
            "Lighting is not enabled on the test cube.");
    } else {
        inspector_->setPlainText("Scene\n\nNo scene object selected.");
    }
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
        statusBar()->showMessage("MorphCube Engine 0.2 | Qt 6 / Irrlicht 1.9 / OpenGL", 5000);
    });
}
