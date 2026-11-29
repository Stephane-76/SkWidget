//=============================================================================
// SkSignal.hpp
/**
 * @page SkSignal
 * @par
 * @par Typed multicast event. A widget exposes one tSignal per event, the
 * application connects lambdas or bound functions to it. No moc, no macro.
 */
//=============================================================================
#ifndef SkSignal_hpp
#define SkSignal_hpp

#include <SkTypes.hpp>
#include <SkClass.hpp>
#include <algorithm>
#include <functional>
#include <vector>

using namespace SkRoot;

namespace SkUI {

	template <class... tArgs>
	class tSignal : tClass {
	public:
		typedef std::function<void(tArgs...)> tSlot;
		typedef tSize tConnection;
	private:
		struct tEntry {
			tConnection m_Id;
			tSlot       m_Slot;
		};
		std::vector<tEntry> m_EntryVector;
		tConnection         m_NextId;
	public:
		tSignal() : tClass(), m_NextId(1) {}
		// Slots are bound to this instance: copying a widget must not copy them.
		tSignal(const tSignal&) : tClass(), m_NextId(1) {}
		tSignal& operator=(const tSignal&) { return *this; }

		// Returns the id to pass to Disconnect. Never 0.
		tConnection Connect(tSlot sSlot) {
			m_EntryVector.push_back({ m_NextId, std::move(sSlot) });
			return m_NextId++;
		}

		// Safe during Emit: the slot is emptied now and dropped after the emit.
		void Disconnect(tConnection sId) {
			for (auto& wEntry : m_EntryVector) {
				if (wEntry.m_Id == sId) {
					wEntry.m_Slot = nullptr;
				}
			}
		}

		void DisconnectAll() {
			for (auto& wEntry : m_EntryVector) {
				wEntry.m_Slot = nullptr;
			}
		}

		tBool Empty() const {
			for (const auto& wEntry : m_EntryVector) {
				if (wEntry.m_Slot) {
					return false;
				}
			}
			return true;
		}

		void Emit(tArgs... sArgs) {
			// Index loop: a slot may Connect during the emit and reallocate the vector.
			for (tSize wInd = 0; wInd < m_EntryVector.size(); wInd++) {
				if (m_EntryVector[wInd].m_Slot) {
					m_EntryVector[wInd].m_Slot(sArgs...);
				}
			}
			// Compact disconnected entries now that nothing iterates.
			m_EntryVector.erase(
				std::remove_if(m_EntryVector.begin(), m_EntryVector.end(),
					[](const tEntry& sEntry) { return !sEntry.m_Slot; }),
				m_EntryVector.end());
		}
	};

} // end of namespace SkUI

#endif
