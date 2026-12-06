#pragma once
#include<Windows.h>
#include"Singleton.h"
#include"ISubsystem.h"

class TimeManager : public Singleton<TimeManager>, public ISubsystem
{
	friend class Singleton<TimeManager>;

public:
	void Initialize();
	void Update();

	float GetDeltaTime() const { return m_deltaTime; }
	float GetTotalTime() const { return m_totalTime; }
	float GetFPS()const { return (m_deltaTime > 0.0f) ? (1.0f / m_deltaTime) : 0.0f; }

	/// <summary>
	/// ISubsystem: 타이머 초기화
	/// </summary>
	bool OnInitialize(const EngineContext& context) override { Initialize(); return true; }

	/// <summary>
	/// ISubsystem: 매 프레임 델타 타임 갱신
	/// </summary>
	void OnUpdate() override { Update(); }
private:
	TimeManager();
	~TimeManager() override;


	LARGE_INTEGER m_frequency;
	LARGE_INTEGER m_prevCount;

	float m_deltaTime;
	float m_totalTime;
};

