#include "IrrlichtViewport.h"

#include <irrlicht.h>

#include <QDebug>
#include <QMouseEvent>
#include <QPaintEngine>
#include <QResizeEvent>
#include <QShowEvent>
#include <QWheelEvent>
#include <QtMath>

#include <cmath>

IrrlichtViewport::IrrlichtViewport(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_NativeWindow);
    setAttribute(Qt::WA_PaintOnScreen);
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);

    renderTimer_.setInterval(16);
    connect(&renderTimer_, &QTimer::timeout, this, &IrrlichtViewport::renderFrame);
}

IrrlichtViewport::~IrrlichtViewport()
{
    renderTimer_.stop();

    if (device_) {
        device_->drop();
        device_ = nullptr;
    }
}

QPaintEngine* IrrlichtViewport::paintEngine() const
{
    return nullptr;
}

void IrrlichtViewport::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);

    if (!device_ && !initializeIrrlicht()) {
        qWarning() << "MorphCube: Irrlicht could not initialize the OpenGL viewport.";
    }
}

bool IrrlichtViewport::initializeIrrlicht()
{
    irr::SIrrlichtCreationParameters parameters;
    parameters.DeviceType = irr::EIDT_WIN32;
    parameters.DriverType = irr::video::EDT_OPENGL;
    parameters.WindowId = reinterpret_cast<void*>(winId());
    parameters.WindowSize = irr::core::dimension2d<irr::u32>(
        static_cast<irr::u32>(qMax(width(), 1)),
        static_cast<irr::u32>(qMax(height(), 1)));
    parameters.Bits = 32;
    parameters.Stencilbuffer = true;
    parameters.Vsync = true;
    parameters.AntiAlias = 2;

    device_ = irr::createDeviceEx(parameters);
    if (!device_) {
        qCritical() << "MorphCube: createDeviceEx failed for Irrlicht/OpenGL.";
        return false;
    }

    driver_ = device_->getVideoDriver();
    sceneManager_ = device_->getSceneManager();

    if (!driver_ || !sceneManager_) {
        qCritical() << "MorphCube: Irrlicht did not provide a video driver or scene manager.";
        device_->drop();
        device_ = nullptr;
        driver_ = nullptr;
        sceneManager_ = nullptr;
        return false;
    }

    device_->setWindowCaption(L"MorphCube Scene View");

    cube_ = sceneManager_->addCubeSceneNode(1.5f);
    if (cube_) {
        cube_->setPosition(irr::core::vector3df(0.0f, 0.75f, 0.0f));
        cube_->setMaterialFlag(irr::video::EMF_LIGHTING, false);
        cube_->setMaterialFlag(irr::video::EMF_BACK_FACE_CULLING, false);
        setCubeSelected(cubeSelected_);
    }

    camera_ = sceneManager_->addCameraSceneNode(
        nullptr,
        irr::core::vector3df(7.0f, 6.0f, -7.0f),
        irr::core::vector3df(0.0f, 0.7f, 0.0f));

    if (camera_) {
        camera_->setNearValue(0.1f);
        camera_->setFarValue(500.0f);
        updateCamera();
    }

    driver_->OnResize(irr::core::dimension2d<irr::u32>(
        static_cast<irr::u32>(qMax(width(), 1)),
        static_cast<irr::u32>(qMax(height(), 1))));

    renderTimer_.start();
    qInfo() << "MorphCube: Irrlicht 1.9 OpenGL viewport initialized.";
    return true;
}

void IrrlichtViewport::setCubeSelected(bool selected)
{
    cubeSelected_ = selected;

    if (!cube_)
        return;

    auto& material = cube_->getMaterial(0);
    material.DiffuseColor = selected
        ? irr::video::SColor(255, 255, 190, 70)
        : irr::video::SColor(255, 80, 170, 220);
    material.AmbientColor = material.DiffuseColor;
}

void IrrlichtViewport::setCubeTransform(const QVector3D& position,
                                                const QVector3D& rotation,
                                                const QVector3D& scale)
{
    if (!cube_)
        return;

    cube_->setPosition(irr::core::vector3df(position.x(), position.y(), position.z()));
    cube_->setRotation(irr::core::vector3df(rotation.x(), rotation.y(), rotation.z()));
    cube_->setScale(irr::core::vector3df(scale.x(), scale.y(), scale.z()));
}

void IrrlichtViewport::updateCamera()
{
    if (!camera_)
        return;

    const float yaw = qDegreesToRadians(cameraYaw_);
    const float pitch = qDegreesToRadians(cameraPitch_);
    const float horizontal = cameraDistance_ * std::cos(pitch);

    const irr::core::vector3df position(
        horizontal * std::sin(yaw),
        cameraDistance_ * std::sin(pitch),
        horizontal * std::cos(yaw));

    camera_->setPosition(position + irr::core::vector3df(0.0f, 0.7f, 0.0f));
    camera_->setTarget(irr::core::vector3df(0.0f, 0.7f, 0.0f));
    camera_->setUpVector(irr::core::vector3df(0.0f, 1.0f, 0.0f));
}

void IrrlichtViewport::drawEditorGrid()
{
    if (!driver_)
        return;

    driver_->setTransform(irr::video::ETS_WORLD, irr::core::IdentityMatrix);

    const irr::video::SColor gridColor(255, 65, 73, 86);
    const irr::f32 extent = 10.0f;

    for (int i = -10; i <= 10; ++i) {
        const irr::f32 value = static_cast<irr::f32>(i);
        if (i != 0) {
            driver_->draw3DLine(
                irr::core::vector3df(value, 0.0f, -extent),
                irr::core::vector3df(value, 0.0f, extent),
                gridColor);
            driver_->draw3DLine(
                irr::core::vector3df(-extent, 0.0f, value),
                irr::core::vector3df(extent, 0.0f, value),
                gridColor);
        }
    }

    driver_->draw3DLine(
        irr::core::vector3df(-extent, 0.015f, 0.0f),
        irr::core::vector3df(extent, 0.015f, 0.0f),
        irr::video::SColor(255, 230, 75, 75)); // X axis

    driver_->draw3DLine(
        irr::core::vector3df(0.0f, -extent, 0.0f),
        irr::core::vector3df(0.0f, extent, 0.0f),
        irr::video::SColor(255, 85, 210, 125)); // Y axis

    driver_->draw3DLine(
        irr::core::vector3df(0.0f, 0.015f, -extent),
        irr::core::vector3df(0.0f, 0.015f, extent),
        irr::video::SColor(255, 85, 145, 245)); // Z axis
}

void IrrlichtViewport::renderFrame()
{
    if (!device_ || !driver_ || !sceneManager_)
        return;

    device_->getTimer()->tick();

    if (driver_->beginScene(true, true, irr::video::SColor(255, 27, 32, 42))) {
        drawEditorGrid();
        sceneManager_->drawAll();
        driver_->endScene();
    }
}

void IrrlichtViewport::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);

    if (driver_) {
        driver_->OnResize(irr::core::dimension2d<irr::u32>(
            static_cast<irr::u32>(qMax(event->size().width(), 1)),
            static_cast<irr::u32>(qMax(event->size().height(), 1))));
    }
}

void IrrlichtViewport::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::RightButton || event->button() == Qt::MiddleButton) {
        rotating_ = true;
        lastMousePosition_ = event->position().toPoint();
        setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }

    QWidget::mousePressEvent(event);
}

void IrrlichtViewport::mouseMoveEvent(QMouseEvent* event)
{
    if (rotating_) {
        const QPoint current = event->position().toPoint();
        const QPoint delta = current - lastMousePosition_;
        lastMousePosition_ = current;

        cameraYaw_ += static_cast<float>(delta.x()) * 0.45f;
        cameraPitch_ = qBound(-80.0f,
                              cameraPitch_ - static_cast<float>(delta.y()) * 0.35f,
                              80.0f);
        updateCamera();
        event->accept();
        return;
    }

    QWidget::mouseMoveEvent(event);
}

void IrrlichtViewport::mouseReleaseEvent(QMouseEvent* event)
{
    if (rotating_ && (event->button() == Qt::RightButton || event->button() == Qt::MiddleButton)) {
        rotating_ = false;
        unsetCursor();
        event->accept();
        return;
    }

    QWidget::mouseReleaseEvent(event);
}

void IrrlichtViewport::wheelEvent(QWheelEvent* event)
{
    const float steps = static_cast<float>(event->angleDelta().y()) / 120.0f;
    cameraDistance_ = qBound(2.5f, cameraDistance_ - steps * 0.8f, 40.0f);
    updateCamera();
    event->accept();
}
