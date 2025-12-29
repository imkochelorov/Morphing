#include "Window.h"
#include "ModelEntity.h"
#include "SkyboxEntity.h"

#include <QApplication>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QCheckBox>
#include <QOpenGLContext>
#include <QScreen>
#include <QDoubleSpinBox>
#include <QVBoxLayout>
#include "Base/GLWidget.hpp"

#include <qdebug.h>

#include <cmath>

Window::Window() noexcept
{
	const auto formatFPS = [](const auto value) {
		return QString("FPS: %1").arg(QString::number(value));
	};

	auto fps = new QLabel(formatFPS(0), this);
	fps->setStyleSheet("QLabel { color : white; }");

	auto layout = new QVBoxLayout();
	layout->addWidget(fps, 1);

	QGridLayout *controlLayout = new QGridLayout();
	QGridLayout *morphLayout = new QGridLayout();
	QGridLayout *directionalLayout = new QGridLayout();
	QGridLayout *spotLayout = new QGridLayout();


	QLabel *morphingLabel = new QLabel("Morphing:");
	controlLayout->addWidget(morphingLabel, 0, 0);
	controlLayout->addItem(morphLayout, 1, 0);

	controlLayout->addItem(directionalLayout, 3, 0);
	controlLayout->addItem(spotLayout, 5, 0);

	morphSlider = new QSlider(Qt::Horizontal);
	morphSlider->setRange(0, 100);
	morphSlider->setValue(0);
	connect(morphSlider, &QSlider::valueChanged, this, &Window::onMorphChanged);
	morphLayout->addWidget(morphSlider);

	QLabel *directionalLabel = new QLabel("Directional light:");
	controlLayout->addWidget(directionalLabel, 2, 0);

	QLabel *spotLabel = new QLabel("Spot light:");
	controlLayout->addWidget(spotLabel, 4, 0);

	QCheckBox *directionalLight = new QCheckBox("Use");
	connect(directionalLight, &QCheckBox::toggled, this, &Window::setDirectionalLight);
	directionalLayout->addWidget(directionalLight, 0, 0);


	QGridLayout *directionalDirLayout = new QGridLayout();
	directionalLayout->addItem(directionalDirLayout, 1, 0);
	QLabel *directionalDirLabel = new QLabel("Direction:");
	directionalDirLayout->addWidget(directionalDirLabel, 0, 0);

	dirDirX = new QDoubleSpinBox();
	dirDirY = new QDoubleSpinBox();
	dirDirZ = new QDoubleSpinBox();

	dirDirX->setRange(-1.0, 1.0);
	dirDirY->setRange(-1.0, 1.0);
	dirDirZ->setRange(-1.0, 1.0);
	dirDirX->setSingleStep(0.05);
	dirDirY->setSingleStep(0.05);
	dirDirZ->setSingleStep(0.05);
	dirDirX->setValue(0.0);
	dirDirY->setValue(-1.0);
	dirDirZ->setValue(0.0);

	directionalDirLayout->addWidget(dirDirX, 0, 1);
	directionalDirLayout->addWidget(dirDirY, 0, 2);
	directionalDirLayout->addWidget(dirDirZ, 0, 3);

	connect(dirDirX, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);
	connect(dirDirY, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);
	connect(dirDirZ, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);



	QGridLayout *directionalAmbLayout = new QGridLayout();
	directionalLayout->addItem(directionalAmbLayout, 2, 0);

	QLabel *directionalAmbLabel = new QLabel("Ambient:");
	directionalAmbLayout->addWidget(directionalAmbLabel, 0, 0);

	dirAmbX = new QDoubleSpinBox();
	dirAmbY = new QDoubleSpinBox();
	dirAmbZ = new QDoubleSpinBox();

	dirAmbX->setRange(0.0, 1.0);
	dirAmbY->setRange(0.0, 1.0);
	dirAmbZ->setRange(0.0, 1.0);
	dirAmbX->setSingleStep(0.05);
	dirAmbY->setSingleStep(0.05);
	dirAmbZ->setSingleStep(0.05);
	dirAmbX->setValue(0.2);
	dirAmbY->setValue(0.2);
	dirAmbZ->setValue(0.2);

	directionalAmbLayout->addWidget(dirAmbX, 0, 1);
	directionalAmbLayout->addWidget(dirAmbY, 0, 2);
	directionalAmbLayout->addWidget(dirAmbZ, 0, 3);

	connect(dirAmbX, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);
	connect(dirAmbY, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);
	connect(dirAmbZ, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);


	QGridLayout *directionalDiffLayout = new QGridLayout();
	directionalLayout->addItem(directionalDiffLayout, 2, 1);
	QLabel *directionalDiffLabel = new QLabel("Diffuse:");
	directionalDiffLayout->addWidget(directionalDiffLabel, 0, 0);

	dirDiffX = new QDoubleSpinBox();
	dirDiffY = new QDoubleSpinBox();
	dirDiffZ = new QDoubleSpinBox();

	dirDiffX->setRange(0.0, 1.0);
	dirDiffY->setRange(0.0, 1.0);
	dirDiffZ->setRange(0.0, 1.0);
	dirDiffX->setSingleStep(0.05);
	dirDiffY->setSingleStep(0.05);
	dirDiffZ->setSingleStep(0.05);
	dirDiffX->setValue(0.8);
	dirDiffY->setValue(0.8);
	dirDiffZ->setValue(0.8);

	directionalDiffLayout->addWidget(dirDiffX, 0, 1);
	directionalDiffLayout->addWidget(dirDiffY, 0, 2);
	directionalDiffLayout->addWidget(dirDiffZ, 0, 3);

	connect(dirDiffX, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);
	connect(dirDiffY, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);
	connect(dirDiffZ, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);


	QGridLayout *directionalSpecLayout = new QGridLayout();
	directionalLayout->addItem(directionalSpecLayout, 2, 2);
	QLabel *directionalSecLabel = new QLabel("Specular:");
	directionalSpecLayout->addWidget(directionalSecLabel, 0, 0);

	dirSpecX = new QDoubleSpinBox();
	dirSpecY = new QDoubleSpinBox();
	dirSpecZ = new QDoubleSpinBox();

	dirSpecX->setRange(0.0, 1.0);
	dirSpecY->setRange(0.0, 1.0);
	dirSpecZ->setRange(0.0, 1.0);
	dirSpecX->setSingleStep(0.05);
	dirSpecY->setSingleStep(0.05);
	dirSpecZ->setSingleStep(0.05);
	dirSpecX->setValue(0.6);
	dirSpecY->setValue(0.6);
	dirSpecZ->setValue(0.6);

	directionalSpecLayout->addWidget(dirSpecX, 0, 1);
	directionalSpecLayout->addWidget(dirSpecY, 0, 2);
	directionalSpecLayout->addWidget(dirSpecZ, 0, 3);

	connect(dirSpecX, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);
	connect(dirSpecY, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);
	connect(dirSpecZ, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);


	QCheckBox *spotLight = new QCheckBox("Use");
	connect(spotLight, &QCheckBox::toggled, this, &Window::setSpotLight);
	spotLayout->addWidget(spotLight, 0, 0);


	QGridLayout *spotDirLayout = new QGridLayout();
	spotLayout->addItem(spotDirLayout, 1, 0);

	QLabel *spotDirLabel = new QLabel("Direction:");
	spotDirLayout->addWidget(spotDirLabel, 0, 0);

	spotDirX = new QDoubleSpinBox();
	spotDirY = new QDoubleSpinBox();
	spotDirZ = new QDoubleSpinBox();

	spotDirX->setRange(-1.0, 1.0);
	spotDirY->setRange(-1.0, 1.0);
	spotDirZ->setRange(-1.0, 1.0);
	spotDirX->setSingleStep(0.05);
	spotDirY->setSingleStep(0.05);
	spotDirZ->setSingleStep(0.05);
	spotDirX->setValue(0.00);
	spotDirY->setValue(-1.0);
	spotDirZ->setValue(0.00);

	spotDirLayout->addWidget(spotDirX, 0, 1);
	spotDirLayout->addWidget(spotDirY, 0, 2);
	spotDirLayout->addWidget(spotDirZ, 0, 3);

	connect(spotDirX, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);
	connect(spotDirY, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);
	connect(spotDirZ, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);


	QGridLayout *spotPosLayout = new QGridLayout();
	spotLayout->addItem(spotPosLayout, 1, 1);

	QLabel *spotPosLabel = new QLabel("Position:");
	spotPosLayout->addWidget(spotPosLabel, 0, 0);

	spotPosX = new QDoubleSpinBox();
	spotPosY = new QDoubleSpinBox();
	spotPosZ = new QDoubleSpinBox();

	spotPosX->setRange(-10.0, 10.0);
	spotPosY->setRange(-10.0, 10.0);
	spotPosZ->setRange(-10.0, 10.0);
	spotPosX->setSingleStep(0.5);
	spotPosY->setSingleStep(0.5);
	spotPosZ->setSingleStep(0.5);
	spotPosX->setValue(0.0);
	spotPosY->setValue(3);
	spotPosZ->setValue(0.0);

	spotPosLayout->addWidget(spotPosX, 0, 1);
	spotPosLayout->addWidget(spotPosY, 0, 2);
	spotPosLayout->addWidget(spotPosZ, 0, 3);

	connect(spotPosX, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);
	connect(spotPosY, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);
	connect(spotPosZ, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);


	QGridLayout *spotCutLayout = new QGridLayout();
	spotLayout->addItem(spotCutLayout, 1, 2);
	QLabel *spotCutLabel = new QLabel("Cut:");
	spotCutLayout->addWidget(spotCutLabel, 0, 0);

	spotCutOff = new QDoubleSpinBox();
	spotOuterCutOff = new QDoubleSpinBox();

	spotCutOff->setRange(0.0, 90.0);
	spotOuterCutOff->setRange(-1.0, 90.0);
	spotCutOff->setSingleStep(1.0);
	spotOuterCutOff->setSingleStep(1.00);
	spotCutOff->setValue(45);
	spotOuterCutOff->setValue(60);

	spotCutLayout->addWidget(spotCutOff, 0, 1);
	spotCutLayout->addWidget(spotOuterCutOff, 0, 2);

	connect(spotCutOff, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);
	connect(spotOuterCutOff, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);



	QGridLayout *spotDiffLayout = new QGridLayout();
	spotLayout->addItem(spotDiffLayout, 2, 0);

	QLabel *spotDiffLabel = new QLabel("Diffuse:");
	spotDiffLayout->addWidget(spotDiffLabel, 0, 0);

	spotDiffX = new QDoubleSpinBox();
	spotDiffY = new QDoubleSpinBox();
	spotDiffZ = new QDoubleSpinBox();

	spotDiffX->setRange(0.0, 1.0);
	spotDiffY->setRange(0.0, 1.0);
	spotDiffZ->setRange(0.0, 1.0);
	spotDiffX->setSingleStep(0.05);
	spotDiffY->setSingleStep(0.05);
	spotDiffZ->setSingleStep(0.05);
	spotDiffX->setValue(1);
	spotDiffY->setValue(1);
	spotDiffZ->setValue(1);

	spotDiffLayout->addWidget(spotDiffX, 0, 1);
	spotDiffLayout->addWidget(spotDiffY, 0, 2);
	spotDiffLayout->addWidget(spotDiffZ, 0, 3);

	connect(spotDiffX, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);
	connect(spotDiffY, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);
	connect(spotDiffZ, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);


	QGridLayout *spotSpecLayout = new QGridLayout();
	spotLayout->addItem(spotSpecLayout, 2, 1);

	QLabel *spotSpecLabel = new QLabel("Specular:");
	spotSpecLayout->addWidget(spotSpecLabel, 0, 0);

	spotSpecX = new QDoubleSpinBox();
	spotSpecY = new QDoubleSpinBox();
	spotSpecZ = new QDoubleSpinBox();

	spotSpecX->setRange(0.0, 1.0);
	spotSpecY->setRange(0.0, 1.0);
	spotSpecZ->setRange(0.0, 1.0);
	spotSpecX->setSingleStep(0.05);
	spotSpecY->setSingleStep(0.05);
	spotSpecZ->setSingleStep(0.05);
	spotSpecX->setValue(1);
	spotSpecY->setValue(1);
	spotSpecZ->setValue(1);

	spotSpecLayout->addWidget(spotSpecX, 0, 1);
	spotSpecLayout->addWidget(spotSpecY, 0, 2);
	spotSpecLayout->addWidget(spotSpecZ, 0, 3);

	connect(spotSpecX, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);
	connect(spotSpecY, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);
	connect(spotSpecZ, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);


	QGridLayout *spotSettLayout = new QGridLayout();
	spotLayout->addItem(spotSettLayout, 2, 2);

	QLabel *spotSettLabel = new QLabel("Settings:");
	spotSettLayout->addWidget(spotSettLabel, 0, 0);

	spotConstant = new QDoubleSpinBox();
	spotLinear = new QDoubleSpinBox();
	spotQuadratic = new QDoubleSpinBox();

	spotConstant->setRange(0.0, 1.0);
	spotLinear->setRange(0.0, 1.0);
	spotQuadratic->setRange(0.0, 1.0);
	spotConstant->setSingleStep(0.01);
	spotLinear->setSingleStep(0.01);
	spotQuadratic->setSingleStep(0.01);
	spotConstant->setValue(1);
	spotLinear->setValue(0.09f);
	spotQuadratic->setValue(0.032f);

	spotSettLayout->addWidget(spotConstant, 0, 1);
	spotSettLayout->addWidget(spotLinear, 0, 2);
	spotSettLayout->addWidget(spotQuadratic, 0, 3);

	connect(spotConstant, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);
	connect(spotLinear, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);
	connect(spotQuadratic, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Window::onLightChanged);



	layout->addLayout(controlLayout);

	setLayout(layout);

	timer_.start();
	deltaTimer_.start();

	setFocusPolicy(Qt::StrongFocus);
	setMouseTracking(true);

	inputTimer_ = new QTimer(this);
	connect(inputTimer_, &QTimer::timeout, this, &Window::processInput);
	inputTimer_->start(16);

	connect(this, &Window::updateUI, [=, this] {
		fps->setText(formatFPS(ui_.fps));
	});
}

Window::~Window()
{
	const auto guard = bindContext();

	sceneGraph_.reset();
	renderer_.reset();
	camera_.reset();
}

void Window::onInit()
{
	openglContext_ = std::make_shared<OpenGLContext>(QOpenGLContext::currentContext()->functions());

	camera_ = std::make_unique<Camera>();
	camera_->setPosition(QVector3D(0.0f, 2.0f, 0.0f));
	camera_->setYaw(0.0f);
	camera_->setPitch(-30.0f);
	camera_->setMoveSpeed(25.0f);
	camera_->setMouseSensitivity(0.1f);

	sceneGraph_ = std::make_unique<SceneGraph>();

	renderer_ = std::make_unique<SceneRenderer>(openglContext_);
	if (!renderer_->initialize())
	{
		return;
	}

	if (!initializeScene())
	{
		return;
	}

	openglContext_->functions()->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Window::onRender()
{
	const auto guard = captureMetrics();

	float deltaTime = 0.016f;
	camera_->update(deltaTime);

	sceneGraph_->update(deltaTime);

	renderer_->renderScene(sceneGraph_.get(), camera_.get());

	++frameCount_;

	update();
}

void Window::onResize(const size_t width, const size_t height)
{
	if (openglContext_)
	{
		openglContext_->functions()->glViewport(0, 0, static_cast<GLint>(width), static_cast<GLint>(height));
	}

	if (camera_)
	{
		const auto aspect = static_cast<float>(width) / static_cast<float>(height);
		const auto zNear = 0.1f;
		const auto zFar = 100.0f;
		const auto fov = 60.0f;
		camera_->setPerspective(fov, aspect, zNear, zFar);
	}
}

Window::PerfomanceMetricsGuard::PerfomanceMetricsGuard(std::function<void()> callback)
	: callback_{std::move(callback)}
{
}

Window::PerfomanceMetricsGuard::~PerfomanceMetricsGuard()
{
	if (callback_)
	{
		callback_();
	}
}

auto Window::captureMetrics() -> PerfomanceMetricsGuard
{
	return PerfomanceMetricsGuard{
		[&] {
			if (timer_.elapsed() >= 1000)
			{
				const auto elapsedSeconds = static_cast<float>(timer_.restart()) / 1000.0f;
				ui_.fps = static_cast<size_t>(std::round(frameCount_ / elapsedSeconds));
				frameCount_ = 0;
				emit updateUI();
			}
		}};
}

bool Window::initializeScene()
{
	auto model = std::make_shared<ModelEntity>("Model");
	model->setShaderProgram(renderer_->getModelShader());

	if (!model->loadFromGLTF(":/Models/Duck.glb", ":/Models/Bottle.glb"))
		return false;

	model->setScale(QVector3D(0.01f, 0.01f, 0.01f));
	model->setPosition(QVector3D(2.0f, 0.0f, 0.0f));

	auto skybox = std::make_shared<SkyboxEntity>("Skybox");
	skybox->setShaderProgram(renderer_->getSkyboxShader());

	QStringList skyboxFaces;
	skyboxFaces << ":/Textures/sky-cube/px.png"
				<< ":/Textures/sky-cube/nx.png"
				<< ":/Textures/sky-cube/py.png"
				<< ":/Textures/sky-cube/ny.png"
				<< ":/Textures/sky-cube/pz.png"
				<< ":/Textures/sky-cube/nz.png";

	if (!skybox->loadCubemap(skyboxFaces))
	{
		return false;
	}

	sceneGraph_->addEntity(skybox, "SkyboxNode");
	sceneGraph_->addEntity(model, "ModelNode");

	return true;
}

void Window::processInput()
{
	if (!camera_)
		return;

	float deltaTime = deltaTimer_.restart() / 1000.0f;

	deltaTime = qMin(deltaTime, 0.1f);

	camera_->processKeyboardInput(pressedKeys_, deltaTime);
}

void Window::mousePressEvent(QMouseEvent * event)
{
	if (event->button() == Qt::LeftButton)
	{
		lastMousePos_ = event->pos();
		firstMouse_ = true;
	}
	fgl::GLWidget::mousePressEvent(event);
}

void Window::mouseMoveEvent(QMouseEvent * event)
{
	if (!camera_)
		return;

	if (event->buttons() & Qt::LeftButton)
	{
		if (firstMouse_)
		{
			lastMousePos_ = event->pos();
			firstMouse_ = false;
		}

		float xOffset = event->pos().x() - lastMousePos_.x();
		float yOffset = lastMousePos_.y() - event->pos().y();

		lastMousePos_ = event->pos();

		camera_->processMouseMovement(xOffset, yOffset);
	}

	fgl::GLWidget::mouseMoveEvent(event);
}

void Window::keyPressEvent(QKeyEvent * event)
{
	pressedKeys_.insert(event->key());
	fgl::GLWidget::keyPressEvent(event);
}

void Window::keyReleaseEvent(QKeyEvent * event)
{
	pressedKeys_.remove(event->key());
	fgl::GLWidget::keyReleaseEvent(event);
}

void Window::setDirectionalLight(bool checked)
{
	DirLight dirLight = renderer_->getDirectionalLight();
	dirLight.useLight = checked;
	renderer_->setDirectionalLight(dirLight);
	onLightChanged();
}

void Window::setSpotLight(bool checked)
{
	SpotLight spotLight = renderer_->getSpotLight();
	spotLight.useLight = checked;
	renderer_->setSpotLight(spotLight);
	onLightChanged();
}


void Window::onLightChanged()
{
	DirLight dirLight = renderer_->getDirectionalLight();
	dirLight.direction = QVector3D(dirDirX->value(), dirDirY->value(), dirDirZ->value());
	dirLight.ambient = QVector3D(dirAmbX->value(), dirAmbY->value(), dirAmbZ->value());
	dirLight.diffuse = QVector3D(dirDiffX->value(), dirDiffY->value(), dirDiffZ->value());
	dirLight.specular = QVector3D(dirSpecX->value(), dirSpecY->value(), dirSpecZ->value());
	renderer_->setDirectionalLight(dirLight);

	SpotLight spotLight = renderer_->getSpotLight();
	spotLight.direction = QVector3D(spotDirX->value(), spotDirY->value(), spotDirZ->value());
	spotLight.position = QVector3D(spotPosX->value(), spotPosY->value(), spotPosZ->value());
	spotLight.diffuse = QVector3D(spotDiffX->value(), spotDiffY->value(), spotDiffZ->value());
	spotLight.specular = QVector3D(spotSpecX->value(), spotSpecY->value(), spotSpecZ->value());
	spotLight.cutOff = float(cos(qDegreesToRadians(spotCutOff->value())));
	spotLight.outerCutOff = float(cos(qDegreesToRadians(spotOuterCutOff->value())));

	spotLight.constant = spotConstant->value();
	spotLight.linear = spotLinear->value();
	spotLight.quadratic = spotQuadratic->value();

	renderer_->setSpotLight(spotLight);
}

void Window::onMorphChanged(int value)
{
	float morphFactor = value / 100.0f;

	auto node = sceneGraph_->findNode("ModelNode");
	if (!node) return;

	auto entity = node->getEntity();
	auto model = std::dynamic_pointer_cast<ModelEntity>(entity);
	if (model) model->setMorphFactor(morphFactor);
}