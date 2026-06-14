//Made by Benjamin Aitken Youtube Channel

#ifndef UNICODE
#define UNICODE
#endif

#ifndef _UNICODE
#define _UNICODE
#endif

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <memory>
#include <cmath>
#include <random>
#include <algorithm>
#include <sstream>

#undef COLOR_BACKGROUND

namespace EngineConfig 
{
    const wchar_t* const WINDOW_CLASS_NAME = L"Win32PongRetroClass";
    const wchar_t* const WINDOW_TITLE = L"Pongine";
    
    constexpr int DEFAULT_WINDOW_WIDTH = 500;
    constexpr int DEFAULT_WINDOW_HEIGHT = 500;
    
    constexpr double PHYSICS_TARGET_FPS = 60.0;
    constexpr double TIME_STEP = 1.0 / PHYSICS_TARGET_FPS;
    
    constexpr double PADDLE_SPEED_UNITS = 100.0;
    constexpr double INITIAL_BALL_SPEED_UNITS = 450.0;
    constexpr double MAXIMUM_BALL_SPEED_LIMIT = 950.0;
    constexpr double BALL_ACCELERATION_FACTOR = 1.06;
    
    constexpr float PADDLE_WIDTH_PX = 18.0f;
    constexpr float PADDLE_HEIGHT_PX = 100.0f;
    constexpr float BALL_SIZE_PX = 18.0f; 
    
    constexpr int VICTORY_SCORE_THRESHOLD = 10;
    
    const COLORREF COLOR_BACKGROUND = RGB(0, 0, 0);      
    const COLORREF COLOR_WALLS = RGB(255, 255, 255);      
    const COLORREF COLOR_NET = RGB(200, 200, 200);       
    const COLORREF COLOR_PADDLE_WHITE = RGB(255, 255, 255);
    const COLORREF COLOR_PLAYER_PADDLE = RGB(255, 255, 255); 
    const COLORREF COLOR_BALL_WHITE = RGB(255, 255, 255);   
    const COLORREF COLOR_TEXT_PRIMARY = RGB(255, 255, 255); 
    const COLORREF COLOR_TEXT_MUTED = RGB(150, 150, 150);  
    const COLORREF COLOR_PARTICLE_GLOW = RGB(255, 255, 255); 
}

class DebugDiagnosticPipeline 
{
public:
    static void LogEngineEvent(const std::string& component, const std::string& traceMessage) 
    {
        std::string form = "[PONG RUNTIME LOG] [" + component + "] " + traceMessage + "\n";
        OutputDebugStringA(form.c_str());
    }

    static void LogResourceError(const std::string& subsystem, const std::string& errorDetail, DWORD trackingId) 
    {
        std::stringstream ss;
        ss << "[PONG FATAL TRACK ERROR] [" << subsystem << "] " << errorDetail << " | WIN32_CODE: " << trackingId << "\n";
        OutputDebugStringA(ss.str().c_str());
    }
};

struct Vector2D 
{
    double x = 0.0;
    double y = 0.0;

    Vector2D() = default;
    Vector2D(double initialX, double initialY) : x(initialX), y(initialY) {}

    Vector2D operator+(const Vector2D& operand) const { return { x + operand.x, y + operand.y }; }
    Vector2D operator-(const Vector2D& operand) const { return { x - operand.x, y - operand.y }; }
    Vector2D operator*(double scalarValue) const { return { x * scalarValue, y * scalarValue }; }
    
    Vector2D& operator+=(const Vector2D& operand) 
    {
        x += operand.x;
        y += operand.y;
        return *this;
    }

    Vector2D& operator*=(double scalarValue) 
    {
        x *= scalarValue;
        y *= scalarValue;
        return *this;
    }

    double ComputeMagnitude() const 
    {
        return std::sqrt((x * x) + (y * y));
    }

    void NormalizeVector() 
    {
        double magnitude = ComputeMagnitude();
        if (magnitude > 0.00001) 
        {
            x /= magnitude;
            y /= magnitude;
        }
    }
};

struct Rect2D 
{
    double left = 0.0;
    double top = 0.0;
    double right = 0.0;
    double bottom = 0.0;

    Rect2D() = default;
    Rect2D(double l, double t, double r, double b) : left(l), top(t), right(r), bottom(b) {}

    bool EvaluatesOverlap(const Rect2D& comparativeBound) const 
    {
        if (right < comparativeBound.left || left > comparativeBound.right) return false;
        if (bottom < comparativeBound.top || top > comparativeBound.bottom) return false;
        return true;
    }
};

class HardwareInputRegistry 
{
private:
    bool physicalKeyStates[256];

public:
    HardwareInputRegistry() 
    {
        ResetRegistryBuffer();
    }

    void UpdateKeyPosition(WPARAM virtualKeyCode, bool frameStateIsDown) 
    {
        if (virtualKeyCode < 256) 
        {
            physicalKeyStates[virtualKeyCode] = frameStateIsDown;
        }
    }

    bool QueryKeyState(WPARAM virtualKeyCode) const 
    {
        if (virtualKeyCode < 256) 
        {
            return physicalKeyStates[virtualKeyCode];
        }
        return false;
    }

    void ResetRegistryBuffer() 
    {
        for (int i = 0; i < 256; ++i) 
        {
            physicalKeyStates[i] = false;
        }
    }
};

class PaddleEntity 
{
private:
    Vector2D operationalCoordinates;
    float dimensionalWidth;
    float dimensionalHeight;
    double operationalSpeed;
    COLORREF graphicColorHex;

public:
    PaddleEntity(double spawnX, double spawnY, float width, float height) 
        : operationalCoordinates(spawnX, spawnY), dimensionalWidth(width), dimensionalHeight(height), 
          operationalSpeed(EngineConfig::PADDLE_SPEED_UNITS), graphicColorHex(EngineConfig::COLOR_PADDLE_WHITE) {}

    void ProcessVelocityVectorUp(double deltaTime) 
    {
        operationalCoordinates.y -= operationalSpeed * deltaTime;
        if (operationalCoordinates.y < 30.0) operationalCoordinates.y = 30.0;
    }

    void ProcessVelocityVectorDown(double deltaTime, double maximumBoundaryY) 
    {
        operationalCoordinates.y += operationalSpeed * deltaTime;
        if (operationalCoordinates.y + dimensionalHeight > maximumBoundaryY - 30.0) 
        {
            operationalCoordinates.y = maximumBoundaryY - 30.0 - dimensionalHeight;
        }
    }

    void InterceptTargetBall(const Vector2D& targetBallPosition, double deltaTime, double maximumBoundaryY) 
    {
        double currentCenterY = operationalCoordinates.y + (dimensionalHeight / 2.0);
        double targetDisplacement = targetBallPosition.y - currentCenterY;
        
        if (std::abs(targetDisplacement) > 15.0) 
        {
            if (targetDisplacement > 0.0) ProcessVelocityVectorDown(deltaTime, maximumBoundaryY);
            else ProcessVelocityVectorUp(deltaTime);
        }
    }

    void SynchronizeCoordinates(double lockedPosX, double forceResetY) 
    {
        operationalCoordinates.x = lockedPosX;
        operationalCoordinates.y = forceResetY;
    }

    void Draw(HDC targetDeviceContext) const 
    {
        HBRUSH currentSolidBrush = CreateSolidBrush(graphicColorHex);
        HBRUSH originalBrush = (HBRUSH)SelectObject(targetDeviceContext, currentSolidBrush);
        
        RECT boundingBox;
        boundingBox.left = static_cast<long>(operationalCoordinates.x);
        boundingBox.top = static_cast<long>(operationalCoordinates.y);
        boundingBox.right = static_cast<long>(operationalCoordinates.x + dimensionalWidth);
        boundingBox.bottom = static_cast<long>(operationalCoordinates.y + dimensionalHeight);
        
        Rectangle(targetDeviceContext, boundingBox.left, boundingBox.top, boundingBox.right, boundingBox.bottom);
        
        SelectObject(targetDeviceContext, originalBrush);
        DeleteObject(currentSolidBrush);
    }

    Rect2D FetchBoundingBox() const 
    {
        return Rect2D(operationalCoordinates.x, operationalCoordinates.y, 
                      operationalCoordinates.x + dimensionalWidth, operationalCoordinates.y + dimensionalHeight);
    }

    Vector2D GetCoordinates() const { return operationalCoordinates; }
    float GetDimensionalHeight() const { return dimensionalHeight; }
    float GetDimensionalWidth() const { return dimensionalWidth; }
};

class BallEntity 
{
private:
    Vector2D translationalCoordinates;
    Vector2D trajectoryVector;
    double scaleSpeed;
    float physicalDiameter;
    std::mt19937 randomBitGenerator;

public:
    BallEntity(double centerPointX, double centerPointY, float radiusValue) 
        : translationalCoordinates(centerPointX, centerPointY), scaleSpeed(EngineConfig::INITIAL_BALL_SPEED_UNITS), 
          physicalDiameter(radiusValue) 
    {
        std::random_device systemSeed;
        randomBitGenerator.seed(systemSeed());
    }

    void ExecuteDeploymentReset(double arenaCenterX, double arenaCenterY) 
    {
        translationalCoordinates.x = arenaCenterX - (physicalDiameter / 2.0);
        translationalCoordinates.y = arenaCenterY - (physicalDiameter / 2.0);
        scaleSpeed = EngineConfig::INITIAL_BALL_SPEED_UNITS;
        
        std::uniform_real_distribution<double> angularDistribution(-40.0, 40.0);
        double convertedRadAngle = angularDistribution(randomBitGenerator) * (3.141592653589793 / 180.0);
        
        std::uniform_int_distribution<int> systemDirectionFlip(0, 1);
        double directionalScalar = (systemDirectionFlip(randomBitGenerator) == 0) ? 1.0 : -1.0;
        
        trajectoryVector.x = directionalScalar * std::cos(convertedRadAngle);
        trajectoryVector.y = std::sin(convertedRadAngle);
        trajectoryVector.NormalizeVector();
    }

    void UpdateStepPosition(double deltaTime) 
    {
        translationalCoordinates += trajectoryVector * (scaleSpeed * deltaTime);
    }

    void InvertVerticalVelocity() 
    {
        trajectoryVector.y = -trajectoryVector.y;
    }

    void HandlePaddleCollision(const PaddleEntity& struckPaddle, bool isLeftSidePaddle) 
    {
        double internalCenterY = struckPaddle.GetCoordinates().y + (struckPaddle.GetDimensionalHeight() / 2.0);
        double strikeRelativeDeltaY = (translationalCoordinates.y + (physicalDiameter / 2.0)) - internalCenterY;
        
        double normalizedIntersectScalar = strikeRelativeDeltaY / (struckPaddle.GetDimensionalHeight() / 2.0);
        double modifiedBounceDeflectionAngle = normalizedIntersectScalar * 1.15; 
        
        trajectoryVector.x = (isLeftSidePaddle ? 1.0 : -1.0) * std::cos(modifiedBounceDeflectionAngle);
        trajectoryVector.y = std::sin(modifiedBounceDeflectionAngle);
        trajectoryVector.NormalizeVector();
        
        scaleSpeed = std::min(scaleSpeed * EngineConfig::BALL_ACCELERATION_FACTOR, EngineConfig::MAXIMUM_BALL_SPEED_LIMIT);
    }

    void Draw(HDC targetDeviceContext) const 
    {
        HBRUSH currentSolidBrush = CreateSolidBrush(EngineConfig::COLOR_BALL_WHITE);
        HBRUSH originalBrush = (HBRUSH)SelectObject(targetDeviceContext, currentSolidBrush);
        
        int drawLeft = static_cast<int>(translationalCoordinates.x);
        int drawTop = static_cast<int>(translationalCoordinates.y);
        int downright = static_cast<int>(translationalCoordinates.x + physicalDiameter);
        int drawBottom = static_cast<int>(translationalCoordinates.y + physicalDiameter);
        
        Rectangle(targetDeviceContext, drawLeft, drawTop, downright, drawBottom);
        
        SelectObject(targetDeviceContext, originalBrush);
        DeleteObject(currentSolidBrush);
    }

    void SynchronizeCoordinates(double overrideX, double overrideY) 
    {
        translationalCoordinates.x = overrideX;
        translationalCoordinates.y = overrideY;
    }

    Rect2D FetchBoundingBox() const 
    {
        return Rect2D(translationalCoordinates.x, translationalCoordinates.y, 
                      translationalCoordinates.x + physicalDiameter, translationalCoordinates.y + physicalDiameter);
    }

    Vector2D GetCoordinates() const { return translationalCoordinates; }
    Vector2D GetTrajectoryVector() const { return trajectoryVector; }
    float GetDiameter() const { return physicalDiameter; }
};

struct VisualParticle 
{
    Vector2D currentPosition;
    Vector2D currentVelocity;
    COLORREF activeColor;
    double currentLifeDuration;
    double absoluteMaxLife;
    int internalScalePx;
};

class MicroParticleEmitter 
{
private:
    std::vector<VisualParticle> trackingVectorPool;
    std::mt19937 mathematicalGeneratorEngine;

public:
    MicroParticleEmitter() 
    {
        std::random_device systemSeed;
        mathematicalGeneratorEngine.seed(systemSeed());
    }

    void TriggerBurstSparks(Vector2D sourcePoint, Vector2D structuralImpactVelocity, int countInstance) 
    {
        std::uniform_real_distribution<double> angularDistribution(0.0, 6.283185307179586);
        std::uniform_real_distribution<double> velocityDistribution(40.0, 180.0);
        std::uniform_real_distribution<double> longevityDistribution(0.15, 0.55);
        std::uniform_int_distribution<int> scaleDistribution(2, 5);
        
        for (int i = 0; i < countInstance; ++i) 
        {
            VisualParticle spark;
            spark.currentPosition = sourcePoint;
            
            double randomRadAngle = angularDistribution(mathematicalGeneratorEngine);
            double coreMagnitude = velocityDistribution(mathematicalGeneratorEngine);
            
            spark.currentVelocity.x = (structuralImpactVelocity.x * -0.25) + (std::cos(randomRadAngle) * coreMagnitude);
            spark.currentVelocity.y = (std::sin(randomRadAngle) * coreMagnitude * 0.7);
            
            spark.absoluteMaxLife = longevityDistribution(mathematicalGeneratorEngine);
            spark.currentLifeDuration = spark.absoluteMaxLife;
            spark.internalScalePx = scaleDistribution(mathematicalGeneratorEngine);
            spark.activeColor = EngineConfig::COLOR_PARTICLE_GLOW;
            
            trackingVectorPool.push_back(spark);
        }
    }

    void ExecuteLifecycleUpdate(double deltaTime) 
    {
        for (auto iterator = trackingVectorPool.begin(); iterator != trackingVectorPool.end();) 
        {
            iterator->currentLifeDuration -= deltaTime;
            iterator->currentPosition += iterator->currentVelocity * deltaTime;
            
            if (iterator->currentLifeDuration <= 0.0) iterator = trackingVectorPool.erase(iterator);
            else ++iterator;
        }
    }

    void Draw(HDC targetDeviceContext) const 
    {
        for (const auto& spark : trackingVectorPool) 
        {
            double lifespanRatio = spark.currentLifeDuration / spark.absoluteMaxLife;
            
            BYTE greyModulator = static_cast<BYTE>(255 * lifespanRatio);
            HBRUSH dynamicBrush = CreateSolidBrush(RGB(greyModulator, greyModulator, greyModulator));
            
            RECT pixelBound;
            pixelBound.left = static_cast<long>(spark.currentPosition.x);
            pixelBound.top = static_cast<long>(spark.currentPosition.y);
            pixelBound.right = static_cast<long>(spark.currentPosition.x + spark.internalScalePx);
            pixelBound.bottom = static_cast<long>(spark.currentPosition.y + spark.internalScalePx);
            
            FillRect(targetDeviceContext, &pixelBound, dynamicBrush);
            DeleteObject(dynamicBrush);
        }
    }

    void CompletePurge() 
    {
        trackingVectorPool.clear();
    }
};

class FiniteGameContext;

class DynamicBaseState 
{
protected:
    FiniteGameContext& operationalEnvironmentContext;

public:
    DynamicBaseState(FiniteGameContext& externalEnvironmentContext) 
        : operationalEnvironmentContext(externalEnvironmentContext) {}
    virtual ~DynamicBaseState() = default;

    virtual void OnInitState() = 0;
    virtual void ProcessInputFrame(const HardwareInputRegistry& inputRegistry) = 0;
    virtual void UpdateSequence(double deltaTime) = 0;
    virtual void BuildRenderBuffer(HDC backBufferContext, int viewportWidth, int viewportHeight) = 0;
};

class GraphicalMenuState;
class GraphicalGameplayState;
class GraphicalPauseState;
class GraphicalGameOverState;

class FiniteGameContext 
{
private:
    std::shared_ptr<DynamicBaseState> structuralCurrentState;
    bool systemExecutionIsActive;
    
public:
    std::unique_ptr<PaddleEntity> leftmostPlayerPaddle;
    std::unique_ptr<PaddleEntity> rightmostSystemPaddle;
    std::unique_ptr<BallEntity> activeGameBall;
    std::unique_ptr<MicroParticleEmitter> physicsParticleFX;
    
    int internalScoreP1 = 0;
    int internalScoreP2 = 0;
    bool runtimeAIVersusActive = true;
    int identityLastWinnerUnit = 0;
    int menuCursorSelectionIndex = 0;

    FiniteGameContext() : systemExecutionIsActive(true) 
    {
        physicsParticleFX = std::make_unique<MicroParticleEmitter>();
        DebugDiagnosticPipeline::LogEngineEvent("FiniteGameContext", "Subsystem Components Successfully Allocated.");
    }

    void RouteStateTransition(std::shared_ptr<DynamicBaseState> nextStateInstance) 
    {
        structuralCurrentState = nextStateInstance;
        structuralCurrentState->OnInitState();
        DebugDiagnosticPipeline::LogEngineEvent("FiniteGameContext", "Operational State Transition Routing Done.");
    }

    void RouteInput(const HardwareInputRegistry& hardwareRegistry) 
    {
        if (structuralCurrentState) structuralCurrentState->ProcessInputFrame(hardwareRegistry);
    }

    void RouteUpdate(double deltaTime) 
    {
        if (structuralCurrentState) structuralCurrentState->UpdateSequence(deltaTime);
    }

    void RouteRender(HDC backBufferContext, int areaWidth, int areaHeight) 
    {
        if (structuralCurrentState) structuralCurrentState->BuildRenderBuffer(backBufferContext, areaWidth, areaHeight);
    }

    void SynchronizeMatchArenaLayout(int arenaWidth, int arenaHeight) 
    {
        float verticalMiddle = static_cast<float>(arenaHeight) / 2.0f;
        float offsetPaddleCenter = verticalMiddle - (EngineConfig::PADDLE_HEIGHT_PX / 2.0f);
        
        if (!leftmostPlayerPaddle) 
        {
            leftmostPlayerPaddle = std::make_unique<PaddleEntity>(
                35.0, offsetPaddleCenter, EngineConfig::PADDLE_WIDTH_PX, EngineConfig::PADDLE_HEIGHT_PX);
        }
        else 
        {
            leftmostPlayerPaddle->SynchronizeCoordinates(35.0, offsetPaddleCenter);
        }

        if (!rightmostSystemPaddle) 
        {
            rightmostSystemPaddle = std::make_unique<PaddleEntity>(
                arenaWidth - 35.0 - EngineConfig::PADDLE_WIDTH_PX, offsetPaddleCenter, 
                EngineConfig::PADDLE_WIDTH_PX, EngineConfig::PADDLE_HEIGHT_PX);
        }
        else 
        {
            rightmostSystemPaddle->SynchronizeCoordinates(arenaWidth - 35.0 - EngineConfig::PADDLE_WIDTH_PX, offsetPaddleCenter);
        }

        if (!activeGameBall) 
        {
            activeGameBall = std::make_unique<BallEntity>(arenaWidth / 2.0, arenaHeight / 2.0, EngineConfig::BALL_SIZE_PX);
        }
        
        activeGameBall->ExecuteDeploymentReset(arenaWidth / 2.0, arenaHeight / 2.0);
        physicsParticleFX->CompletePurge();
    }

    void CompleteGlobalReset() 
    {
        internalScoreP1 = 0;
        internalScoreP2 = 0;
        identityLastWinnerUnit = 0;
    }

    void HaltExecutionPipeline() { systemExecutionIsActive = false; }
    bool VerificationPipelineStatus() const { return systemExecutionIsActive; }
};

class LayoutRendererUtils 
{
public:
    static void OutputCustomText(HDC hdc, int targetX, int targetY, const std::wstring& printString, 
                                 COLORREF fontColor, int systemFontHeight, bool textIsBold = false) 
    {
        HFONT customizedFontHandle = CreateFontW(
            systemFontHeight, 0, 0, 0, textIsBold ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE, 
            ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, 
            DEFAULT_PITCH | FF_DONTCARE, L"Comic sans MS");
            
        HFONT historicalFontHandle = (HFONT)SelectObject(hdc, customizedFontHandle);
        
        SetTextColor(hdc, fontColor);
        SetBkMode(hdc, TRANSPARENT);
        
        TextOutW(hdc, targetX, targetY, printString.c_str(), static_cast<int>(printString.length()));
        
        SelectObject(hdc, historicalFontHandle);
        DeleteObject(customizedFontHandle);
    }

    static void OutputCenteredCustomText(HDC hdc, int screenWidth, int axisY, const std::wstring& rawString, 
                                         COLORREF activeColor, int fontHeight, bool makeBold = false) 
    {
        HFONT dynamicFont = CreateFontW(
            fontHeight, 0, 0, 0, makeBold ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE, 
            ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, 
            DEFAULT_PITCH | FF_DONTCARE, L"Comic sans MS");
            
        HFONT baselineFont = (HFONT)SelectObject(hdc, dynamicFont);
        
        SetTextColor(hdc, activeColor);
        SetBkMode(hdc, TRANSPARENT);
        
        SIZE stringDimensionsSize;
        GetTextExtentPoint32W(hdc, rawString.c_str(), static_cast<int>(rawString.length()), &stringDimensionsSize);
        
        int computedCenterX = (screenWidth - stringDimensionsSize.cx) / 2;
        TextOutW(hdc, computedCenterX, axisY, rawString.c_str(), static_cast<int>(rawString.length()));
        
        SelectObject(hdc, baselineFont);
        DeleteObject(dynamicFont);
    }
};

class MainMenuState : public DynamicBaseState 
{
private:
    int selectedIndex = 0;
    const std::vector<std::string> options = { "Player vs AI", "Player vs Player", "Exit Game" };
    bool changeLockActive = false;

public:
    MainMenuState(FiniteGameContext& runtimeEnv) : DynamicBaseState(runtimeEnv) {}

    void OnInitState() override 
    {
        operationalEnvironmentContext.CompleteGlobalReset();
    }

    void ProcessInputFrame(const HardwareInputRegistry& inputRegistry) override;
    void UpdateSequence(double deltaTime) override {}
    void BuildRenderBuffer(HDC backBufferContext, int viewportWidth, int viewportHeight) override;
};

class GameplayState : public DynamicBaseState 
{
private:
    void ProcessCollisions();
    bool transitionPauseLock = false;

public:
    GameplayState(FiniteGameContext& trackingContext) : DynamicBaseState(trackingContext) {}
    void OnInitState() override;
    void ProcessInputFrame(const HardwareInputRegistry& inputRegistry) override;
    void UpdateSequence(double deltaTime) override;
    void BuildRenderBuffer(HDC backBufferContext, int viewportWidth, int viewportHeight) override;
};

class PauseState : public DynamicBaseState 
{
private:
    bool processingKeyReleaseToggle = false;

public:
    PauseState(FiniteGameContext& structuralStateEnv) : DynamicBaseState(structuralStateEnv) {}
    void OnInitState() override {}
    void ProcessInputFrame(const HardwareInputRegistry& inputRegistry) override;
    void UpdateSequence(double deltaTime) override {}
    void BuildRenderBuffer(HDC backBufferContext, int viewportWidth, int viewportHeight) override;
};

class GameOverState : public DynamicBaseState 
{
public:
    GameOverState(FiniteGameContext& structuralStateEnv) : DynamicBaseState(structuralStateEnv) {}
    void OnInitState() override {}
    void ProcessInputFrame(const HardwareInputRegistry& inputRegistry) override;
    void UpdateSequence(double deltaTime) override;
    void BuildRenderBuffer(HDC backBufferContext, int viewportWidth, int viewportHeight) override;
};

void MainMenuState::ProcessInputFrame(const HardwareInputRegistry& inputRegistry) 
{
    if (inputRegistry.QueryKeyState(VK_UP) || inputRegistry.QueryKeyState('W')) 
    {
        if (!changeLockActive) 
        {
            selectedIndex--;
            if (selectedIndex < 0) selectedIndex = 2;
            changeLockActive = true;
        }
    }
    else if (inputRegistry.QueryKeyState(VK_DOWN) || inputRegistry.QueryKeyState('S')) 
    {
        if (!changeLockActive) 
        {
            selectedIndex++;
            if (selectedIndex > 2) selectedIndex = 0;
            changeLockActive = true;
        }
    }
    else if (inputRegistry.QueryKeyState(VK_RETURN)) 
    {
        if (!changeLockActive) 
        {
            if (selectedIndex == 0) 
            {
                operationalEnvironmentContext.runtimeAIVersusActive = true;
                operationalEnvironmentContext.RouteStateTransition(std::make_shared<GameplayState>(operationalEnvironmentContext));
            }
            else if (selectedIndex == 1) 
            {
                operationalEnvironmentContext.runtimeAIVersusActive = false;
                operationalEnvironmentContext.RouteStateTransition(std::make_shared<GameplayState>(operationalEnvironmentContext));
            }
            else if (selectedIndex == 2) 
            {
                operationalEnvironmentContext.HaltExecutionPipeline();
            }
            changeLockActive = true;
        }
    }
    else 
    {
        changeLockActive = false;
    }
}

void MainMenuState::BuildRenderBuffer(HDC backBufferContext, int viewportWidth, int viewportHeight) 
{
    RECT fillArea = { 0, 0, viewportWidth, viewportHeight };
    HBRUSH backgroundSolidBrush = CreateSolidBrush(EngineConfig::COLOR_BACKGROUND);
    FillRect(backBufferContext, &fillArea, backgroundSolidBrush);
    DeleteObject(backgroundSolidBrush);

    LayoutRendererUtils::OutputCenteredCustomText(backBufferContext, viewportWidth, 100, L"PONGINE", EngineConfig::COLOR_PLAYER_PADDLE, 65, true);
    LayoutRendererUtils::OutputCenteredCustomText(backBufferContext, viewportWidth, 180, L"Made by Benjamin Aitken", EngineConfig::COLOR_TEXT_MUTED, 18, false);

    COLORREF colorOpt1 = (selectedIndex == 0) ? EngineConfig::COLOR_BALL_WHITE : EngineConfig::COLOR_TEXT_PRIMARY;
    COLORREF colorOpt2 = (selectedIndex == 1) ? EngineConfig::COLOR_BALL_WHITE : EngineConfig::COLOR_TEXT_PRIMARY;
    COLORREF colorOpt3 = (selectedIndex == 2) ? EngineConfig::COLOR_BALL_WHITE : EngineConfig::COLOR_TEXT_PRIMARY;

    std::wstring stringOpt1 = (selectedIndex == 0) ? L"-> PLAYER VS COMPUTER <-" : L"PLAYER VS COMPUTER";
    std::wstring stringOpt2 = (selectedIndex == 1) ? L"-> PLAYER VS PLAYER <-" : L"PLAYER VS PLAYER";
    std::wstring stringOpt3 = (selectedIndex == 2) ? L"-> EXIT PONGINE <-" : L"EXIT PONGINE";

    LayoutRendererUtils::OutputCenteredCustomText(backBufferContext, viewportWidth, 310, stringOpt1, colorOpt1, 26, selectedIndex == 0);
    LayoutRendererUtils::OutputCenteredCustomText(backBufferContext, viewportWidth, 370, stringOpt2, colorOpt2, 26, selectedIndex == 1);
    LayoutRendererUtils::OutputCenteredCustomText(backBufferContext, viewportWidth, 430, stringOpt3, colorOpt3, 26, selectedIndex == 2);

    LayoutRendererUtils::OutputCenteredCustomText(backBufferContext, viewportWidth, 540, L"P1: WASD P2: ARROW KEYS P TO PAUSE", EngineConfig::COLOR_TEXT_MUTED, 16, false);
}

void GameplayState::OnInitState() 
{
    operationalEnvironmentContext.SynchronizeMatchArenaLayout(EngineConfig::DEFAULT_WINDOW_WIDTH, EngineConfig::DEFAULT_WINDOW_HEIGHT);
}

void GameplayState::ProcessCollisions() 
{
    auto& ball = *operationalEnvironmentContext.activeGameBall;
    auto& playerPaddle = *operationalEnvironmentContext.leftmostPlayerPaddle;
    auto& secondaryPaddle = *operationalEnvironmentContext.rightmostSystemPaddle;
    auto& particleEmitterSystem = *operationalEnvironmentContext.physicsParticleFX;

    if (ball.GetCoordinates().y <= 30.0) 
    {
        ball.InvertVerticalVelocity();
        Vector2D pulsePos(ball.GetCoordinates().x + (ball.GetDiameter() / 2.0), 30.0);
        particleEmitterSystem.TriggerBurstSparks(pulsePos, ball.GetTrajectoryVector() * 120.0, 6);
    }
    else if (ball.GetCoordinates().y + ball.GetDiameter() >= EngineConfig::DEFAULT_WINDOW_HEIGHT - 30.0) 
    {
        ball.InvertVerticalVelocity();
        Vector2D pulsePos(ball.GetCoordinates().x + (ball.GetDiameter() / 2.0), EngineConfig::DEFAULT_WINDOW_HEIGHT - 30.0);
        particleEmitterSystem.TriggerBurstSparks(pulsePos, ball.GetTrajectoryVector() * 120.0, 6);
    }

    Rect2D ballBoundingContainer = ball.FetchBoundingBox();
    Rect2D primaryPaddleBox = playerPaddle.FetchBoundingBox();
    Rect2D comparisonPaddleBox = secondaryPaddle.FetchBoundingBox();

    if (ball.GetTrajectoryVector().x < 0.0) 
    {
        if (ballBoundingContainer.EvaluatesOverlap(primaryPaddleBox)) 
        {
            ball.HandlePaddleCollision(playerPaddle, true);
            Vector2D contactPoint(playerPaddle.GetCoordinates().x + playerPaddle.GetDimensionalWidth(), 
                                  ball.GetCoordinates().y + (ball.GetDiameter() / 2.0));
            particleEmitterSystem.TriggerBurstSparks(contactPoint, ball.GetTrajectoryVector() * 200.0, 14);
        }
    }
    else if (ball.GetTrajectoryVector().x > 0.0) 
    {
        if (ballBoundingContainer.EvaluatesOverlap(comparisonPaddleBox)) 
        {
            ball.HandlePaddleCollision(secondaryPaddle, false);
            Vector2D contactPoint(secondaryPaddle.GetCoordinates().x, ball.GetCoordinates().y + (ball.GetDiameter() / 2.0));
            particleEmitterSystem.TriggerBurstSparks(contactPoint, ball.GetTrajectoryVector() * 200.0, 14);
        }
    }
}

void GameplayState::ProcessInputFrame(const HardwareInputRegistry& inputRegistry) 
{
    if (inputRegistry.QueryKeyState('P')) 
    {
        if (!transitionPauseLock) 
        {
            operationalEnvironmentContext.RouteStateTransition(std::make_shared<PauseState>(operationalEnvironmentContext));
            transitionPauseLock = true;
        }
    }
    else 
    {
        transitionPauseLock = false;
    }

    if (inputRegistry.QueryKeyState('W')) operationalEnvironmentContext.leftmostPlayerPaddle->ProcessVelocityVectorUp(EngineConfig::TIME_STEP);
    if (inputRegistry.QueryKeyState('S')) operationalEnvironmentContext.leftmostPlayerPaddle->ProcessVelocityVectorDown(EngineConfig::TIME_STEP, EngineConfig::DEFAULT_WINDOW_HEIGHT);

    if (!operationalEnvironmentContext.runtimeAIVersusActive) 
    {
        if (inputRegistry.QueryKeyState(VK_UP)) operationalEnvironmentContext.rightmostSystemPaddle->ProcessVelocityVectorUp(EngineConfig::TIME_STEP);
        if (inputRegistry.QueryKeyState(VK_DOWN)) operationalEnvironmentContext.rightmostSystemPaddle->ProcessVelocityVectorDown(EngineConfig::TIME_STEP, EngineConfig::DEFAULT_WINDOW_HEIGHT);
    }
}

void GameplayState::UpdateSequence(double deltaTime) 
{
    auto& ball = *operationalEnvironmentContext.activeGameBall;
    auto& secondaryPaddle = *operationalEnvironmentContext.rightmostSystemPaddle;
    auto& particleEmitterSystem = *operationalEnvironmentContext.physicsParticleFX;

    if (operationalEnvironmentContext.runtimeAIVersusActive) 
    {
        secondaryPaddle.InterceptTargetBall(ball.GetCoordinates(), deltaTime, EngineConfig::DEFAULT_WINDOW_HEIGHT);
    }

    ball.UpdateStepPosition(deltaTime);
    ProcessCollisions();

    if (ball.GetCoordinates().x < 0.0) 
    {
        operationalEnvironmentContext.internalScoreP2++;
        particleEmitterSystem.TriggerBurstSparks(Vector2D(40.0, EngineConfig::DEFAULT_WINDOW_HEIGHT / 2.0), Vector2D(350.0, 0.0), 40);
        
        if (operationalEnvironmentContext.internalScoreP2 >= EngineConfig::VICTORY_SCORE_THRESHOLD) 
        {
            operationalEnvironmentContext.identityLastWinnerUnit = 2;
            operationalEnvironmentContext.RouteStateTransition(std::make_shared<GameOverState>(operationalEnvironmentContext));
        }
        else ball.ExecuteDeploymentReset(EngineConfig::DEFAULT_WINDOW_WIDTH / 2.0, EngineConfig::DEFAULT_WINDOW_HEIGHT / 2.0);
    }
    else if (ball.GetCoordinates().x > EngineConfig::DEFAULT_WINDOW_WIDTH) 
    {
        operationalEnvironmentContext.internalScoreP1++;
        particleEmitterSystem.TriggerBurstSparks(Vector2D(EngineConfig::DEFAULT_WINDOW_WIDTH - 40.0, EngineConfig::DEFAULT_WINDOW_HEIGHT / 2.0), Vector2D(-350.0, 0.0), 40);
        
        if (operationalEnvironmentContext.internalScoreP1 >= EngineConfig::VICTORY_SCORE_THRESHOLD) 
        {
            operationalEnvironmentContext.identityLastWinnerUnit = 1;
            operationalEnvironmentContext.RouteStateTransition(std::make_shared<GameOverState>(operationalEnvironmentContext));
        }
        else ball.ExecuteDeploymentReset(EngineConfig::DEFAULT_WINDOW_WIDTH / 2.0, EngineConfig::DEFAULT_WINDOW_HEIGHT / 2.0);
    }

    particleEmitterSystem.ExecuteLifecycleUpdate(deltaTime);
}

void GameplayState::BuildRenderBuffer(HDC backBufferContext, int viewportWidth, int viewportHeight) 
{
    RECT matchCourtRect = { 0, 0, viewportWidth, viewportHeight };
    HBRUSH backgroundBrush = CreateSolidBrush(EngineConfig::COLOR_BACKGROUND);
    FillRect(backBufferContext, &matchCourtRect, backgroundBrush);
    DeleteObject(backgroundBrush);

    HBRUSH wallBrush = CreateSolidBrush(EngineConfig::COLOR_WALLS);
    RECT boundaryCeiling = { 0, 0, viewportWidth, 30 };
    RECT boundaryFloor = { 0, viewportHeight - 30, viewportWidth, viewportHeight };
    FillRect(backBufferContext, &boundaryCeiling, wallBrush);
    FillRect(backBufferContext, &boundaryFloor, wallBrush);
    DeleteObject(wallBrush);

    HBRUSH centerNetBrush = CreateSolidBrush(EngineConfig::COLOR_NET);
    for (int segmentY = 40; segmentY < viewportHeight - 40; segmentY += 30) 
    {
        RECT netSegment = { (viewportWidth / 2) - 3, segmentY, (viewportWidth / 2) + 3, segmentY + 15 };
        FillRect(backBufferContext, &netSegment, centerNetBrush);
    }
    DeleteObject(centerNetBrush);

    std::wstring displayStringScoreP1 = std::to_wstring(operationalEnvironmentContext.internalScoreP1);
    std::wstring displayStringScoreP2 = std::to_wstring(operationalEnvironmentContext.internalScoreP2);

    LayoutRendererUtils::OutputCustomText(backBufferContext, (viewportWidth / 2) - 130, 50, displayStringScoreP1, EngineConfig::COLOR_PADDLE_WHITE, 60, true);
    LayoutRendererUtils::OutputCustomText(backBufferContext, (viewportWidth / 2) + 75, 50, displayStringScoreP2, EngineConfig::COLOR_PADDLE_WHITE, 60, true);

    operationalEnvironmentContext.leftmostPlayerPaddle->Draw(backBufferContext);
    operationalEnvironmentContext.rightmostSystemPaddle->Draw(backBufferContext);
    operationalEnvironmentContext.activeGameBall->Draw(backBufferContext);
    operationalEnvironmentContext.physicsParticleFX->Draw(backBufferContext);
}

void PauseState::ProcessInputFrame(const HardwareInputRegistry& inputRegistry) 
{
    if (inputRegistry.QueryKeyState('P') || inputRegistry.QueryKeyState(VK_RETURN)) 
    {
        if (!processingKeyReleaseToggle) 
        {
            operationalEnvironmentContext.RouteStateTransition(std::make_shared<GameplayState>(operationalEnvironmentContext));
            processingKeyReleaseToggle = true;
        }
    }
    else processingKeyReleaseToggle = false;
}

void PauseState::BuildRenderBuffer(HDC backBufferContext, int viewportWidth, int viewportHeight) 
{
    operationalEnvironmentContext.RouteRender(backBufferContext, viewportWidth, viewportHeight);

    HBRUSH shadowPatternOverlayBrush = CreateHatchBrush(HS_DIAGCROSS, RGB(0, 0, 0));
    SetBkColor(backBufferContext, RGB(255, 255, 255));
    SetBkMode(backBufferContext, OPAQUE);
    
    HBRUSH originalBrush = (HBRUSH)SelectObject(backBufferContext, shadowPatternOverlayBrush);
    
    int centerBoxWidth = 400;
    int centerBoxHeight = 180;
    int containerLeft = (viewportWidth - centerBoxWidth) / 2;
    int containerTop = (viewportHeight - centerBoxHeight) / 2;
    
    RECT pauseCardFrame = { containerLeft, containerTop, containerLeft + centerBoxWidth, containerTop + centerBoxHeight };
    HBRUSH cardPlinthBrush = CreateSolidBrush(EngineConfig::COLOR_BACKGROUND);
    FillRect(backBufferContext, &pauseCardFrame, cardPlinthBrush);
    
    HPEN borderWhitePen = CreatePen(PS_SOLID, 2, EngineConfig::COLOR_WALLS);
    HPEN currentPen = (HPEN)SelectObject(backBufferContext, borderWhitePen);
    
    MoveToEx(backBufferContext, pauseCardFrame.left, pauseCardFrame.top, nullptr);
    LineTo(backBufferContext, pauseCardFrame.right, pauseCardFrame.top);
    LineTo(backBufferContext, pauseCardFrame.right, pauseCardFrame.bottom);
    LineTo(backBufferContext, pauseCardFrame.left, pauseCardFrame.bottom);
    LineTo(backBufferContext, pauseCardFrame.left, pauseCardFrame.top);

    LayoutRendererUtils::OutputCenteredCustomText(backBufferContext, viewportWidth, containerTop + 30, L"MATCH PAUSED", EngineConfig::COLOR_WALLS, 32, true);
    LayoutRendererUtils::OutputCenteredCustomText(backBufferContext, viewportWidth, containerTop + 100, L"Press ENTER or P to Resume Match", EngineConfig::COLOR_TEXT_PRIMARY, 18, false);

    SelectObject(backBufferContext, originalBrush);
    SelectObject(backBufferContext, currentPen);
    DeleteObject(shadowPatternOverlayBrush);
    DeleteObject(cardPlinthBrush);
    DeleteObject(borderWhitePen);
}

void GameOverState::ProcessInputFrame(const HardwareInputRegistry& inputRegistry) 
{
    if (inputRegistry.QueryKeyState(VK_RETURN) || inputRegistry.QueryKeyState(VK_ESCAPE)) 
    {
        operationalEnvironmentContext.RouteStateTransition(std::make_shared<MainMenuState>(operationalEnvironmentContext));
    }
}

void GameOverState::UpdateSequence(double deltaTime) 
{
    operationalEnvironmentContext.physicsParticleFX->ExecuteLifecycleUpdate(deltaTime);
}

void GameOverState::BuildRenderBuffer(HDC backBufferContext, int viewportWidth, int viewportHeight) 
{
    RECT displayAreaBoundRect = { 0, 0, viewportWidth, viewportHeight };
    HBRUSH backgroundBrush = CreateSolidBrush(EngineConfig::COLOR_BACKGROUND);
    FillRect(backBufferContext, &displayAreaBoundRect, backgroundBrush);
    DeleteObject(backgroundBrush);

    LayoutRendererUtils::OutputCenteredCustomText(backBufferContext, viewportWidth, 120, L"MATCH FINISHED !", EngineConfig::COLOR_WALLS, 45, true);

    std::wstring victoryDeclarationString;
    COLORREF winningColorHighlight = EngineConfig::COLOR_WALLS;

    if (operationalEnvironmentContext.runtimeAIVersusActive) 
    {
        if (operationalEnvironmentContext.identityLastWinnerUnit == 1) victoryDeclarationString = L"YOU WON!";
        else victoryDeclarationString = L"AI BOB WINS!";
    } 
    else victoryDeclarationString = L"PLAYER " + std::to_wstring(operationalEnvironmentContext.identityLastWinnerUnit) + L" DOMINATES THE ARENA!";

    LayoutRendererUtils::OutputCenteredCustomText(backBufferContext, viewportWidth, 230, victoryDeclarationString, winningColorHighlight, 26, true);

    std::wstring matchTallies = L"Final Tally: " + std::to_wstring(operationalEnvironmentContext.internalScoreP1) + L" to " + std::to_wstring(operationalEnvironmentContext.internalScoreP2);
    LayoutRendererUtils::OutputCenteredCustomText(backBufferContext, viewportWidth, 310, matchTallies, EngineConfig::COLOR_TEXT_PRIMARY, 22, false);

    LayoutRendererUtils::OutputCenteredCustomText(backBufferContext, viewportWidth, 460, L"Press ENTER to Return to Main Menu", EngineConfig::COLOR_TEXT_MUTED, 18, false);
    
    operationalEnvironmentContext.physicsParticleFX->Draw(backBufferContext);
}

class NativeWindowContainerPlatform 
{
private:
    HWND windowHandle;
    HardwareInputRegistry inputRegistry;
    FiniteGameContext coreContext;
    
    HDC memoryBackBufferDC;
    HBITMAP memoryBackBufferBitmap;
    HBITMAP originalBitmapTrackingHandle;
    
    int cachedWidth;
    int cachedHeight;

public:
    NativeWindowContainerPlatform() 
        : windowHandle(nullptr), memoryBackBufferDC(nullptr), memoryBackBufferBitmap(nullptr), 
          originalBitmapTrackingHandle(nullptr), cachedWidth(EngineConfig::DEFAULT_WINDOW_WIDTH), 
          cachedHeight(EngineConfig::DEFAULT_WINDOW_HEIGHT) {}

    bool InstantiateSystemWindow(HINSTANCE applicationInstanceHandle, int structuralShowCommand) 
    {
        WNDCLASSEXW windowClassContainerStruct = { 0 };
        windowClassContainerStruct.cbSize = sizeof(WNDCLASSEXW);
        windowClassContainerStruct.style = CS_HREDRAW | CS_VREDRAW;
        windowClassContainerStruct.lpfnWndProc = StaticWindowRoutingProcedure;
        windowClassContainerStruct.hInstance = applicationInstanceHandle;
        windowClassContainerStruct.hCursor = LoadCursor(nullptr, IDC_ARROW);
        windowClassContainerStruct.hbrBackground = nullptr;
        windowClassContainerStruct.lpszClassName = EngineConfig::WINDOW_CLASS_NAME;
        
        if (!RegisterClassExW(&windowClassContainerStruct)) 
        {
            DebugDiagnosticPipeline::LogResourceError("PlatformClass", "Class Blueprint Insertion Failure", GetLastError());
            return false;
        }

        int screenCenterX = GetSystemMetrics(SM_CXSCREEN);
        int screenCenterY = GetSystemMetrics(SM_CYSCREEN);
        int startX = (screenCenterX - cachedWidth) / 2;
        int startY = (screenCenterY - cachedHeight) / 2;

        DWORD windowStyle = WS_POPUP | WS_SYSMENU;

        windowHandle = CreateWindowExW(
            WS_EX_APPWINDOW | WS_EX_TOPMOST, EngineConfig::WINDOW_CLASS_NAME, EngineConfig::WINDOW_TITLE,
            windowStyle,
            startX, startY, cachedWidth, cachedHeight,
            nullptr, nullptr, applicationInstanceHandle, this);

        if (!windowHandle) 
        {
            DebugDiagnosticPipeline::LogResourceError("PlatformClass", "Window Instantiation Handle Failure", GetLastError());
            return false;
        }

        HDC windowDeviceContext = GetDC(windowHandle);
        memoryBackBufferDC = CreateCompatibleDC(windowDeviceContext);
        memoryBackBufferBitmap = CreateCompatibleBitmap(windowDeviceContext, cachedWidth, cachedHeight);
        originalBitmapTrackingHandle = (HBITMAP)SelectObject(memoryBackBufferDC, memoryBackBufferBitmap);
        ReleaseDC(windowHandle, windowDeviceContext);

        coreContext.RouteStateTransition(std::make_shared<MainMenuState>(coreContext));

        ShowWindow(windowHandle, structuralShowCommand);
        UpdateWindow(windowHandle);

        return true;
    }

    void ExecuteMainMessageLoop() 
    {
        MSG operationalThreadMessage = { 0 };
        auto baselineFrameTimepoint = std::chrono::high_resolution_clock::now();
        double remainingLagTimeAccumulator = 0.0;

        while (coreContext.VerificationPipelineStatus()) 
        {
            while (PeekMessageW(&operationalThreadMessage, nullptr, 0, 0, PM_REMOVE)) 
            {
                TranslateMessage(&operationalThreadMessage);
                DispatchMessageW(&operationalThreadMessage);
                if (operationalThreadMessage.message == WM_QUIT) coreContext.HaltExecutionPipeline();
            }

            if (!coreContext.VerificationPipelineStatus()) break;

            auto loopCurrentTimepoint = std::chrono::high_resolution_clock::now();
            double frameElapsedSecondsDelta = std::chrono::duration<double>(loopCurrentTimepoint - baselineFrameTimepoint).count();
            baselineFrameTimepoint = loopCurrentTimepoint;

            if (frameElapsedSecondsDelta > 0.15) frameElapsedSecondsDelta = 0.15;
            remainingLagTimeAccumulator += frameElapsedSecondsDelta;

            coreContext.RouteInput(inputRegistry);
            while (remainingLagTimeAccumulator >= EngineConfig::TIME_STEP) 
            {
                coreContext.RouteUpdate(EngineConfig::TIME_STEP);
                remainingLagTimeAccumulator -= EngineConfig::TIME_STEP;
            }

            coreContext.RouteRender(memoryBackBufferDC, cachedWidth, cachedHeight);
            HDC surfaceDeviceContext = GetDC(windowHandle);
            BitBlt(surfaceDeviceContext, 0, 0, cachedWidth, cachedHeight, memoryBackBufferDC, 0, 0, SRCCOPY);
            ReleaseDC(windowHandle, surfaceDeviceContext);
            Sleep(2);
        }
    }

    void ReleaseGraphicsResources() 
    {
        if (memoryBackBufferDC) 
        {
            SelectObject(memoryBackBufferDC, originalBitmapTrackingHandle);
            DeleteObject(memoryBackBufferBitmap);
            DeleteDC(memoryBackBufferDC);
        }
    }

private:
    LRESULT HandleWindowMessages(HWND targetWindow, UINT messageID, WPARAM wordParam, LPARAM longParam) 
    {
        switch (messageID) 
        {
            case WM_KEYDOWN:
            {
                inputRegistry.UpdateKeyPosition(wordParam, true);
                if (wordParam == VK_ESCAPE) coreContext.HaltExecutionPipeline();
                return 0;
            }
            case WM_KEYUP:
            {
                inputRegistry.UpdateKeyPosition(wordParam, false);
                return 0;
            }
            case WM_DESTROY:
            {
                coreContext.HaltExecutionPipeline();
                PostQuitMessage(0);
                return 0;
            }
            case WM_PAINT:
            {
                PAINTSTRUCT paintStructData;
                HDC drawDeviceContext = BeginPaint(targetWindow, &paintStructData);
                BitBlt(drawDeviceContext, 0, 0, cachedWidth, cachedHeight, memoryBackBufferDC, 0, 0, SRCCOPY);
                EndPaint(targetWindow, &paintStructData);
                return 0;
            }
            default:
                return DefWindowProcW(targetWindow, messageID, wordParam, longParam);
        }
    }

    static LRESULT CALLBACK StaticWindowRoutingProcedure(HWND windowInstance, UINT executionMsgID, WPARAM wParameter, LPARAM lParameter) 
    {
        NativeWindowContainerPlatform* operationalPlatformPointer = nullptr;
        if (executionMsgID == WM_NCCREATE) 
        {
            CREATESTRUCT* structuralCreationPointer = reinterpret_cast<CREATESTRUCT*>(lParameter);
            operationalPlatformPointer = reinterpret_cast<NativeWindowContainerPlatform*>(structuralCreationPointer->lpCreateParams);
            SetWindowLongPtrW(windowInstance, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(operationalPlatformPointer));
        }
        else operationalPlatformPointer = reinterpret_cast<NativeWindowContainerPlatform*>(GetWindowLongPtrW(windowInstance, GWLP_USERDATA));

        if (operationalPlatformPointer) return operationalPlatformPointer->HandleWindowMessages(windowInstance, executionMsgID, wParameter, lParameter);
        return DefWindowProcW(windowInstance, executionMsgID, wParameter, lParameter);
    }
};

int WINAPI WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPSTR lpCmdLine, _In_ int nShowCmd) 
{
    timeBeginPeriod(1);
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
    
    NativeWindowContainerPlatform graphicalPongApplication;
    
    if (!graphicalPongApplication.InstantiateSystemWindow(hInstance, nShowCmd)) 
    {
        MessageBoxW(nullptr, L"ERR - 4167 - System Window Initialization Failed", L"Engine Failure Notice", MB_OK | MB_ICONERROR);
        return EXIT_FAILURE;
    }

    graphicalPongApplication.ExecuteMainMessageLoop();
    graphicalPongApplication.ReleaseGraphicsResources();
    timeEndPeriod(1);

    return EXIT_SUCCESS;
}