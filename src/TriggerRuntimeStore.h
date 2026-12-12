#pragma once

// ============================================================================
// TriggerRuntimeStore.h - Runtime data for the Trigger Debug panel
//
// Maps a trigger to its extension data and keeps a bounded list of the data of
// destroyed triggers. This header has no YRpp dependency on purpose: the unit
// tests include it without the game headers.
// ============================================================================

#include <cstddef>
#include <map>
#include <utility>
#include <vector>

template<typename Key, typename Value>
class TriggerRuntimeStore
{
public:
	using ValueType = Value;

	explicit TriggerRuntimeStore(std::size_t destroyedMax) : destroyedMax(destroyedMax) {}

	/// Data of a live trigger. Creates the entry on first use.
	Value& Get(Key key) { return entries[key]; }

	/// Data of a live trigger, or nullptr when the trigger was never tracked.
	Value* Find(Key key)
	{
		auto it = entries.find(key);
		return it != entries.end() ? &it->second : nullptr;
	}

	/// Moves the entry into out and drops it. Returns false and leaves out
	/// untouched when the trigger was never tracked: erasing end() would be
	/// undefined behaviour.
	bool Take(Key key, Value& out)
	{
		auto it = entries.find(key);
		if (it == entries.end())
			return false;

		out = std::move(it->second);
		entries.erase(it);
		return true;
	}

	/// Appends the data of a destroyed trigger. The list keeps the newest
	/// entries and drops the oldest one past the cap.
	void PushDestroyed(Value data)
	{
		destroyed.push_back(std::move(data));

		if (destroyed.size() > destroyedMax)
			destroyed.erase(destroyed.begin());
	}

	/// Forgets every trigger, live and destroyed.
	void Clear()
	{
		entries.clear();
		destroyed.clear();
	}

	std::size_t Count() const { return entries.size(); }
	const std::vector<Value>& Destroyed() const { return destroyed; }

private:
	std::map<Key, Value> entries;
	std::vector<Value> destroyed;
	std::size_t destroyedMax;
};

/// Moves the runtime data of a trigger that is about to be destroyed into the
/// destroyed list and stamps the frame. A null trigger touches neither the
/// store nor the trigger, so no key is ever dereferenced.
template<typename Store, typename Trigger>
void TransferDestroyedTrigger(Store& store, Trigger* pTrigger, int destroyedFrame)
{
	if (!pTrigger)
		return;

	typename Store::ValueType data;
	store.Take(pTrigger, data);
	data.DestroyedFrame = destroyedFrame;
	data.Type = pTrigger->Type;
	store.PushDestroyed(std::move(data));
}
