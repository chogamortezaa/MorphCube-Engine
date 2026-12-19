#include "MainWindow.h"
#include "renderer/IrrlichtViewport.h"

#include <QDockWidget>
#include <QFileDialog>
#include <QFileInfo>
#include <QHash>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QStatusBar>
#include <QTreeWidget>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    setWindowTitle("MorphCube Engine 0.3 Preview");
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

    rebuildSceneTree();
    statusBar()->showMessage("Ready | Scene document system");
}

void MainWindow::createSceneDock()
{
    auto* dock = new QDockWidget("Scene", this);
    sceneTree_ = new QTreeWidget(dock);
    sceneTree_->setHeaderHidden(true);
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
    output_->appendPlainText("MorphCube scene document system initialized.");
    output_->appendPlainText("Scene data uses stable IDs and versioned JSON serialization.");
    dock->setWidget(output_);
    addDockWidget(Qt::BottomDockWidgetArea, dock);
}

void MainWindow::rebuildSceneTree()
{
    sceneTree_->clear();
    auto* root = new QTreeWidgetItem(sceneTree_, {"Scene"});
    QHash<QString, QTreeWidgetItem*> items;
    QVector<const MorphCube::SceneNode*> pending;
    cubeItem_ = nullptr;

    for (const MorphCube::SceneNode& node : scene_.nodes())
        pending.append(&node);

    // Add nodes only after their parent has been added, preserving hierarchy
    // even when a file lists children before parents.
    while (!pending.isEmpty()) {
        bool addedAny = false;
        for (int i = 0; i < pending.size();) {
            const MorphCube::SceneNode* node = pending[i];
            QTreeWidgetItem* parentItem = node->parentId.isEmpty()
                ? root : items.value(node->parentId, nullptr);

            if (!parentItem) {
                ++i;
                continue;
            }

            auto* item = new QTreeWidgetItem(parentItem, {node->name});
            item->setData(0, Qt::UserRole, node->id);
            item->setToolTip(0, QString("%1 | %2").arg(node->type, node->id));
            items.insert(node->id, item);
            if (node->type == "Mesh" && node->name == "Cube")
                cubeItem_ = item;
            pending.removeAt(i);
            addedAny = true;
        }

        // Defensive fallback for malformed in-memory data: keep the UI usable.
        if (!addedAny) {
            for (const MorphCube::SceneNode* node : pending) {
                auto* item = new QTreeWidgetItem(root, {node->name});
                item->setData(0, Qt::UserRole, node->id);
                item->setToolTip(0, QString("Unresolved parent | %1").arg(node->id));
                if (node->type == "Mesh" && node->name == "Cube")
                    cubeItem_ = item;
            }
            pending.clear();
        }
    }

    root->setExpanded(true);
    for (auto it = items.begin(); it != items.end(); ++it)
        if (it.value()->parent() != root)
            it.value()->parent()->setExpanded(true);
    sceneTree_->setCurrentItem(cubeItem_ ? cubeItem_ : root);
}

void MainWindow::updateInspector(QTreeWidgetItem* item)
{
    if (!item) {
        inspector_->setPlainText("No object selected.");
        viewport_->setCubeSelected(false);
        return;
    }

    const QString id = item->data(0, Qt::UserRole).toString();
    const MorphCube::SceneNode* node = scene_.findNode(id);
    if (!node) {
        inspector_->setPlainText("Scene root");
        viewport_->setCubeSelected(false);
        return;
    }

    const bool isViewportCube = node->type == "Mesh" && node->name == "Cube";
    viewport_->setCubeSelected(isViewportCube);
    if (isViewportCube) {
        viewport_->setCubeTransform(node->transform.position,
                                    node->transform.rotation,
                                    node->transform.scale);
    }
    const auto& t = node->transform;
    inspector_->setPlainText(
        QString("%1 (%2)\n\nStable ID: %3\nParent ID: %4\n\nTransform\n"
                "  Position: %5, %6, %7\n"
                "  Rotation: %8, %9, %10\n"
                "  Scale: %11, %12, %13\n\n"
                "Asset: not assigned")
            .arg(node->name, node->type, node->id,
                 node->parentId.isEmpty() ? QString("None") : node->parentId)
            .arg(t.position.x()).arg(t.position.y()).arg(t.position.z())
            .arg(t.rotation.x()).arg(t.rotation.y()).arg(t.rotation.z())
            .arg(t.scale.x()).arg(t.scale.y()).arg(t.scale.z()));
}

void MainWindow::saveScene()
{
    if (currentScenePath_.isEmpty()) {
        currentScenePath_ = QFileDialog::getSaveFileName(
            this, "Save MorphCube Scene", "Untitled.mcscene",
            "MorphCube Scene (*.mcscene);;JSON (*.json)");
    }
    if (currentScenePath_.isEmpty())
        return;

    QString error;
    if (!scene_.save(currentScenePath_, &error)) {
        QMessageBox::critical(this, "Save Scene Failed", error);
        output_->appendPlainText("Save failed: " + error);
        return;
    }
    output_->appendPlainText("Saved scene: " + currentScenePath_);
    statusBar()->showMessage("Scene saved", 3000);
}

void MainWindow::openScene()
{
    const QString path = QFileDialog::getOpenFileName(
        this, "Open MorphCube Scene", QString(),
        "MorphCube Scene (*.mcscene *.json);;All files (*.*)");
    if (path.isEmpty())
        return;

    MorphCube::SceneDocument loaded;
    QString error;
    if (!loaded.load(path, &error)) {
        QMessageBox::critical(this, "Open Scene Failed", error);
        output_->appendPlainText("Open failed: " + error);
        return;
    }

    scene_ = loaded;
    currentScenePath_ = path;
    rebuildSceneTree();
    output_->appendPlainText("Opened scene: " + path);
    statusBar()->showMessage("Scene opened", 3000);
}

void MainWindow::createMenus()
{
    auto* fileMenu = menuBar()->addMenu("&File");
    fileMenu->addAction("New Scene", this, [this] {
        scene_.clear();
        currentScenePath_.clear();
        rebuildSceneTree();
        output_->appendPlainText("New scene created.");
    });
    fileMenu->addAction("Open Scene...", this, &MainWindow::openScene);
    fileMenu->addAction("Save Scene", this, &MainWindow::saveScene);
    fileMenu->addAction("Save Scene As...", this, [this] {
        currentScenePath_.clear();
        saveScene();
    });
    fileMenu->addSeparator();
    fileMenu->addAction("Exit", this, &QWidget::close);

    auto* viewMenu = menuBar()->addMenu("&View");
    viewMenu->addAction("Scene");
    viewMenu->addAction("Inspector");
    viewMenu->addAction("Output");

    auto* helpMenu = menuBar()->addMenu("&Help");
    helpMenu->addAction("About MorphCube", this, [this] {
        QMessageBox::about(this, "About MorphCube",
            "MorphCube Engine 0.3 Preview\nQt 6 / Irrlicht 1.9 / OpenGL");
    });
}
