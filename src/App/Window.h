#pragma once

#include "Camera.h"
#include "OpenGLContext.h"
#include "SceneGraph.h"
#include "SceneRenderer.h"
#include "Base/GLWidget.hpp"

#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QSet>
#include <QTimer>
#include <QSlider>

#include <functional>
#include <memory>

class ModelEntity;
class SkyboxEntity;

class Window final : public fgl::GLWidget
{
	Q_OBJECT

public:
	Window() noexcept;
	~Window() override;

public:// fgl::GLWidget
	void onInit() override;
	void onRender() override;
	void onResize(size_t width, size_t height) override;

protected:
	void mousePressEvent(QMouseEvent * event) override;
	void mouseMoveEvent(QMouseEvent * event) override;
	void keyPressEvent(QKeyEvent * event) override;
	void keyReleaseEvent(QKeyEvent * event) override;
	void setDirectionalLight(bool checked);
	void setSpotLight(bool checked);
	void onLightChanged();
	void onMorphChanged(int value);
	std::shared_ptr<ModelEntity> findModelEntity();

private:
	class PerfomanceMetricsGuard final
	{
	public:
		explicit PerfomanceMetricsGuard(std::function<void()> callback);
		~PerfomanceMetricsGuard();

		PerfomanceMetricsGuard(const PerfomanceMetricsGuard &) = delete;
		PerfomanceMetricsGuard(PerfomanceMetricsGuard &&) = delete;

		PerfomanceMetricsGuard & operator=(const PerfomanceMetricsGuard &) = delete;
		PerfomanceMetricsGuard & operator=(PerfomanceMetricsGuard &&) = delete;

	private:
		std::function<void()> callback_;
	};

private:
	[[nodiscard]] PerfomanceMetricsGuard captureMetrics();
	void processInput();
	bool initializeScene();

signals:
	void updateUI();

private:
    GLWidget *glWidget;

	OpenGLContextPtr openglContext_;
	std::unique_ptr<Camera> camera_;
	std::unique_ptr<SceneGraph> sceneGraph_;
	std::unique_ptr<SceneRenderer> renderer_;

	bool firstMouse_{true};
	QPoint lastMousePos_;

	QSet<int> pressedKeys_;

	QTimer * inputTimer_;
	QElapsedTimer deltaTimer_;

	QSlider * morphSlider;

	QDoubleSpinBox * dirDirX;
	QDoubleSpinBox * dirDirY;
	QDoubleSpinBox * dirDirZ;

	QDoubleSpinBox * dirAmbX;
	QDoubleSpinBox * dirAmbY;
	QDoubleSpinBox * dirAmbZ;

	QDoubleSpinBox * dirDiffX;
	QDoubleSpinBox * dirDiffY;
	QDoubleSpinBox * dirDiffZ;

	QDoubleSpinBox * dirSpecX;
	QDoubleSpinBox * dirSpecY;
	QDoubleSpinBox * dirSpecZ;

	QDoubleSpinBox * spotDirX;
	QDoubleSpinBox * spotDirY;
	QDoubleSpinBox * spotDirZ;
	QDoubleSpinBox * spotPosX;
	QDoubleSpinBox * spotPosY;
	QDoubleSpinBox * spotPosZ;
	QDoubleSpinBox * spotCutOff;
	QDoubleSpinBox * spotOuterCutOff;

	QDoubleSpinBox * spotDiffX;
	QDoubleSpinBox * spotDiffY;
	QDoubleSpinBox * spotDiffZ;

	QDoubleSpinBox * spotSpecX;
	QDoubleSpinBox * spotSpecY;
	QDoubleSpinBox * spotSpecZ;

	QDoubleSpinBox * spotConstant;
	QDoubleSpinBox * spotLinear;
	QDoubleSpinBox * spotQuadratic;


	QElapsedTimer timer_;
	size_t frameCount_ = 0;

	struct {
		size_t fps = 0;
	} ui_;
};
