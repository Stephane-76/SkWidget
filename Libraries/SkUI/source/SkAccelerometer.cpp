//=============================================================================
// SkAccelerometer On-screen gesture interface
/**
 * @page SkAccelerometer
 * @par
 * @par SkAccelerometer defines On-screen gesture interface
 */
 //=============================================================================

#include "../include/SkAccelerometer.hpp"
#include "../include/SkWindow.hpp"
#include <cmath>

namespace SkUI {

	tPosTime::tPosTime() : m_Clock(), m_Position{ 0,0 } {}

	tAccelerometer::tAccelerometer() : tClass(),
		m_Widget(nullptr), 
		m_LastIndex(0),
		m_Full(false),
		m_Dx(0),
		m_Dy(0),
		m_Laps(0),
		m_Speed(0),
		m_Distance(0),
		m_Depl(0) {

	}

	void tAccelerometer::SetLastCall(SkPoint sPoint) {
		tPosTime wPosTime;
		wPosTime.m_Position = sPoint;
        wPosTime.m_Clock = std::chrono::steady_clock::now();
		m_QueuePosTime.push(wPosTime);
		if (m_QueuePosTime.size() > 10) m_QueuePosTime.pop();
	}

	void tAccelerometer::EndOfMovement() {
		if (m_QueuePosTime.size() < 5) return;
		tPosTime wBeginPosition;
		tPosTime wEndPosition;
		//tSize wNbElem = m_QueuePosTime.size() - 1;

		wBeginPosition = m_QueuePosTime.front();
		m_QueuePosTime.pop();
		tPosTime wPosition;
		tPosTime wLastPosition;

		while (!m_QueuePosTime.empty()) {
			if (m_QueuePosTime.size() == 0) break;
			wPosition = m_QueuePosTime.front();
			m_QueuePosTime.pop();
			if (wLastPosition.m_Position == wPosition.m_Position) return;
			wLastPosition = wPosition;
		}
		wEndPosition = wLastPosition;
        m_Laps = std::chrono::duration_cast<std::chrono::microseconds>(wEndPosition.m_Clock - wBeginPosition.m_Clock).count() /1000;
		//tLong m_Laps = (wEndPosition.m_Clock - wBeginPosition.m_Clock) / wNbElem;
		if (m_Laps > 300) { return; }

        
		// Space beetween Initial and Begin position
		m_Dx = wEndPosition.m_Position.x() - wBeginPosition.m_Position.x();
		m_Dy = wEndPosition.m_Position.y() - wBeginPosition.m_Position.y();
		// Calcul distance ==============================================================
		m_Distance = (sqrt((m_Dx * m_Dx) + (m_Dy * m_Dy))) /10;
		m_Depl = 0.3;
		const SkScalar CstMaxSpeed = 100.0f;
		// Calcul vitesse ===============================================================
		m_Speed = m_Distance / m_Laps;
		if (m_Speed > 0) {
			// On limite la vitesse sur CstMaxSpeed =====================================
			if (m_Speed > CstMaxSpeed) { m_Speed = CstMaxSpeed; }
			if (m_Speed < -CstMaxSpeed) { m_Speed = -CstMaxSpeed; }
			m_StepClock = std::chrono::steady_clock::now();
			m_Widget->Window()->AddTimer(m_Widget, tDuration(0.01));
		}
	}

	void tAccelerometer::Widget(tWidget* sWidget) { 
		m_Widget = sWidget; 
	};

	tBool tAccelerometer::Active() {
		return((m_Depl > 0) && (m_Speed > 0.01));
	}

	// Step On timer
	tBool tAccelerometer::Step() {
		if (m_Widget == nullptr) { return(false); }
		// The decay was tuned for a 10 ms tick. Scale it by the real elapsed
		// time so a slow machine gives the same movement, just in fewer steps.
		std::chrono::steady_clock::time_point wNow = std::chrono::steady_clock::now();
		double wTicks = std::chrono::duration<double>(wNow - m_StepClock).count() / 0.01;
		m_StepClock = wNow;
		if (wTicks < 0) wTicks = 0;
		if (wTicks > 10) wTicks = 10;
		SkScalar wNew = m_Depl * m_Speed * SkScalar(wTicks);
		m_Speed = m_Speed * SkScalar(pow(0.98, wTicks));
		SkScalar wDrNew = m_Distance * wNew;
		SkScalar wDx_new = (m_Dx * wDrNew) / m_Distance;
		SkScalar wDy_new = (m_Dy * wDrNew) / m_Distance;
		m_Widget->onInertia(wDx_new, wDy_new);
		m_Depl -= SkScalar(0.01 * wTicks);
		tBool wOk = (m_Depl > 0) && (m_Speed > 0.01);
		if (!wOk) {
			m_Widget->Window()->DeleteTimer(m_Widget);
		}
		return(wOk);
	}

	void tAccelerometer::Down(SkPoint sPoint) {
		m_LastIndex = 0;
		m_Full = false;
		SetLastCall(sPoint);
	}
	void tAccelerometer::Move(SkPoint sPoint) {
		SetLastCall(sPoint);
	}
	void tAccelerometer::Up(SkPoint sPoint) {
        //SkPosTime wLastPoint=m_QueuePosTime.back();
        //if (sPoint!=wLastPoint.m_Position)
        EndOfMovement();
		while (!m_QueuePosTime.empty()) m_QueuePosTime.pop();
	}

} // end of namespace SkUI
