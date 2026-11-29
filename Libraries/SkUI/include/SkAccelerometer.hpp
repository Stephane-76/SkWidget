//=============================================================================
// SkAccelerometer On-screen gesture interface
/**
 * @page SkAccelerometer
 * @par
 * @par SkAccelerometer defines On-screen gesture interface
 */
 //=============================================================================
#ifndef SkAccelerometer_hpp
#define SkAccelerometer_hpp
#include <queue>

#include "SkWidget.hpp"

namespace SkUI {
	const tInt Cst_SizeTable = 22;

	// this struct Save time and mouse position
	class tPosTime {
	public:
		
        std::chrono::steady_clock::time_point m_Clock;
		SkPoint m_Position;

		tPosTime();
	};
	
	typedef std::queue<tPosTime> SkQueueOfPosTime;

	class tAccelerometer : public tClass {
	private:
		tWidget*	m_Widget;

		SkQueueOfPosTime	m_QueuePosTime;
		tInt        m_LastIndex;
		tBool       m_Full;							

		SkScalar    m_Dx;
		SkScalar    m_Dy;

		tLong       m_Laps;
		SkScalar    m_Speed;
		SkScalar    m_Distance;

		SkScalar    m_Depl;

		// Last inertia step, so the decay follows real time, not the tick count.
		std::chrono::steady_clock::time_point m_StepClock;

		void SetLastCall(SkPoint sPoint);

		void EndOfMovement();
		
	public:
		tAccelerometer();

		void Widget(tWidget* sWidget);

		tBool Step();
		// True while the inertia still moves the widget.
		tBool Active();

		void Down(SkPoint sPoint);
		void Move(SkPoint sPoint);
		void Up(SkPoint sPoint);

	};

} // end of namespace SkUI
#endif
