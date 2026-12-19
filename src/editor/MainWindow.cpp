#include "MainWindow.h"
#include "renderer/IrrlichtViewport.h"
#include "assets/GltfImporter.h"

#include <QDockWidget>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QFileDialog>
#include <QFileInfo>
#include <QHash>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QStatusBar>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QSignalBlocker>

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
    inspectorPanel_ = new QWidget(dock);
    auto* layout = new QVBoxLayout(inspectorPanel_);
    inspectorInfo_ = new QLabel("Select an object in the Scene panel.", inspectorPanel_);
    inspectorInfo_->setWordWrap(true);
    layout->addWidget(inspectorInfo_);

    auto createTransformGroup = [this, layout](const QString& title,
                                               QDoubleSpinBox* (&editors)[3],
                                               double minimum, double maximum,
                                               double step, double initial) {
        auto* group = new QGroupBox(title, inspectorPanel_);
        auto* form = new QFormLayout(group);
        const char* axes[] = {"X", "Y", "Z"};
        for (int axis = 0; axis < 3; ++axis) {
            editors[axis] = new QDoubleSpinBox(group);
            editors[axis]->setRange(minimum, maximum);
            editors[axis]->setDecimals(3);
            editors[axis]->setSingleStep(step);
            editors[axis]->setValue(initial);
            form->addRow(axes[axis], editors[axis]);
            connect(editors[axis], qOverload<double>(&QDoubleSpinBox::valueChanged),
                    this, [this](double) { if (!updatingInspector_) applyInspectorTransform(); });
        }
        layout->addWidget(group);
    };

    createTransformGroup("Position", positionEditors_, -100000.0, 100000.0, 0.1, 0.0);
    createTransformGroup("Rotation", rotationEditors_, -360000.0, 360000.0, 1.0, 0.0);
    createTransformGroup("Scale", scaleEditors_, 0.001, 100000.0, 0.1, 1.0);
    for (int axis = 0; axis < 3; ++axis) {
        positionEditors_[axis]->setEnabled(false);
        rotationEditors_[axis]->setEnabled(false);
        scaleEditors_[axis]->setEnabled(false);
    }
    layout->addStretch(1);
    dock->setWidget(inspectorPanel_);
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
    updatingInspector_ = true;
    selectedNodeId_.clear();

    if (!item) {
        inspectorInfo_->setText("No object selected.");
        for (int axis = 0; axis < 3; ++axis) {
            positionEditors_[axis]->setEnabled(false);
            rotationEditors_[axis]->setEnabled(false);
            scaleEditors_[axis]->setEnabled(false);
        }
        viewport_->setCubeSelected(false);
        updatingInspector_ = false;
        return;
    }

    const QString id = item->data(0, Qt::UserRole).toString();
    MorphCube::SceneNode* node = scene_.findNode(id);
    if (!node) {
        inspectorInfo_->setText("Scene root");
        for (int axis = 0; axis < 3; ++axis) {
            positionEditors_[axis]->setEnabled(false);
            rotationEditors_[axis]->setEnabled(false);
            scaleEditors_[axis]->setEnabled(false);
        }
        viewport_->setCubeSelected(false);
        updatingInspector_ = false;
        return;
    }

    selectedNodeId_ = id;
    for (int axis = 0; axis < 3; ++axis) {
        positionEditors_[axis]->setEnabled(true);
        rotationEditors_[axis]->setEnabled(true);
        scaleEditors_[axis]->setEnabled(true);
    }
    inspectorInfo_->setText(
        QString("%1 (%2)\nStable ID: %3\nParent ID: %4")
            .arg(node->name, node->type, node->id,
                 node->parentId.isEmpty() ? QString("None") : node->parentId));

    const auto setEditors = [](QDoubleSpinBox* (&editors)[3], const QVector3D& value) {
        const double components[] = {value.x(), value.y(), value.z()};
        for (int axis = 0; axis < 3; ++axis) {
            const QSignalBlocker blocker(editors[axis]);
            editors[axis]->setValue(components[axis]);
        }
    };
    setEditors(positionEditors_, node->transform.position);
    setEditors(rotationEditors_, node->transform.rotation);
    setEditors(scaleEditors_, node->transform.scale);

    const bool isViewportCube = node->type == "Mesh" && node->name == "Cube";
    viewport_->setCubeSelected(isViewportCube);
    if (isViewportCube) {
        viewport_->setCubeTransform(node->transform.position,
                                    node->transform.rotation,
                                    node->transform.scale);
    }
    updatingInspector_ = false;
}

void MainWindow::applyInspectorTransform()
{
    if (updatingInspector_ || selectedNodeId_.isEmpty())
        return;

    MorphCube::SceneNode* node = scene_.findNode(selectedNodeId_);
    if (!node)
        return;

    const auto readEditors = [](QDoubleSpinBox* (&editors)[3]) {
        return QVector3D(static_cast<float>(editors[0]->value()),
                         static_cast<float>(editors[1]->value()),
                         static_cast<float>(editors[2]->value()));
    };
    node->transform.position = readEditors(positionEditors_);
    node->transform.rotation = readEditors(rotationEditors_);
    node->transform.scale = readEditors(scaleEditors_);

    if (node->type == "Mesh" && node->name == "Cube") {
        viewport_->setCubeTransform(node->transform.position,
                                    node->transform.rotation,
                                    node->transform.scale);
    }
    statusBar()->showMessage("Transform updated | Save the scene to keep changes", 2500);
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

void MainWindow::inspectGltfModel()
{
    const QString path = QFileDialog::getOpenFileName(
        this, "Inspect glTF Model", QString(),
        "glTF Models (*.gltf *.glb);;All files (*.*)");
    if (path.isEmpty())
        return;

    MorphCube::ImportedModel model;
    QString error;
    if (!MorphCube::GltfImporter::load(path, &model, &error)) {
        QMessageBox::critical(this, "Model Import Failed", error);
        output_->appendPlainText("glTF import failed: " + error);
        return;
    }

    qsizetype primitiveCount = 0;
    qsizetype morphTargetCount = 0;
    for (const auto& mesh : model.meshes) {
        primitiveCount += mesh.primitives.size();
        for (const auto& primitive : mesh.primitives)
            morphTargetCount += primitive.morphTargets.size();
    }
    const QString summary = QString(
        "File: %1\\nMeshes: %2\\nPrimitives: %3\\nNodes: %4\\nSkins: %5\\nMorph targets: %6\\nAnimations: %7\\nMaterials: %8\\nImages: %9")
        .arg(QFileInfo(path).fileName())
        .arg(model.meshes.size()).arg(primitiveCount).arg(model.nodes.size())
        .arg(model.skins.size()).arg(morphTargetCount).arg(model.animations.size())
        .arg(model.materialCount).arg(model.imageCount);
    output_->appendPlainText("glTF inspected: " + path);
    output_->appendPlainText(summary);
    QMessageBox::information(this, "glTF Model Inspection", summary +
        "\\n\\nGeometry and animation data were parsed. Viewport rendering and scene insertion are not yet implemented.");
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
    fileMenu->addAction("Inspect glTF Model...", this, &MainWindow::inspectGltfModel);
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
