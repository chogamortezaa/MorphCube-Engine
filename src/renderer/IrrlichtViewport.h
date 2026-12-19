#pragma once

#include <QPoint>
#include <QVector3D>
#include <QTimer>
#include <QWidget>

namespace irr {
class IrrlichtDevice;
namespace scene {
class ICameraSceneNode;
class IMeshSceneNode;
class ISceneManager;
}
namespace video {
class IVideoDriver;
}
}

class QMouseEvent;
class QPaintEngine;
class QResizeEvent;
class QShowEvent;
class QWheelEvent;

class IrrlichtViewport final : public QWidget
{
    Q_OBJECT

public:
    explicit IrrlichtViewport(QWidget* parent = nullptr);
    ~IrrlichtViewport() override;

    void setCubeSelected(bool selected);
    void setCubeTransform(const QVector3D& position, const QVector3D& rotation, const QVector3D& scale);

protected:
    QPaintEngine* paintEngine() const override;
    void showEvent(QShowEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private slots:
    void renderFrame();

private:
    bool initializeIrrlicht();
    void updateCamera();
    void drawEditorGrid();

    QTimer renderTimer_;
    irr::IrrlichtDevice* device_ = nullptr;
    irr::video::IVideoDriver* driver_ = nullptr;
    irr::scene::ISceneManager* sceneManager_ = nullptr;
    irr::scene::ICameraSceneNode* camera_ = nullptr;
    irr::scene::IMeshSceneNode* cube_ = nullptr;

    QPoint lastMousePosition_;
    bool rotating_ = false;
    bool cubeSelected_ = false;
    float cameraYaw_ = 35.0f;
    float cameraPitch_ = 25.0f;
    float cameraDistance_ = 9.0f;
};
