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
#include <type_traits>
#include <utility>
#include <vector>

template<typename Key, typename Value>
class TriggerRuntimeStore
{
public:
	using ValueType = Value;

	explicit TriggerRuntimeStore(std::size_t destroyedMax) : destroyedMax(destroyedMax) {}

	/// True for a null key. Pointer keys are the common case for this store;
	/// non-pointer keys are never null.
	static constexpr bool IsNullKey(const Key& key)
	{
		if constexpr (std::is_pointer_v<Key>)
			return key == nullptr;
		else
			return false;
	}

	/// Data of a live trigger. Creates the entry on first use. A null key is
	/// never stored, so a stale or destroyed trigger cannot leave an entry
	/// behind through this path.
	Value& Get(Key key)
	{
		if (IsNullKey(key))
		{
			static Value nullValue{};
			return nullValue;
		}
		return entries[key];
	}

	/// Data of a live trigger, or nullptr when the trigger was never tracked.
	/// A null key is treated as untracked and removes nothing.
	Value* Find(Key key)
	{
		if (IsNullKey(key))
			return nullptr;
		auto it = entries.find(key);
		return it != entries.end() ? &it->second : nullptr;
	}

	/// Moves the entry into out and drops it. Returns false and leaves out
	/// untouched when the trigger was never tracked: erasing end() would be
	/// undefined behaviour. A null key is treated as untracked.
	bool Take(Key key, Value& out)
	{
		if (IsNullKey(key))
			return false;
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

	/// Removes a single live entry. Returns true when an entry was removed.
	/// A null key removes nothing. Use this when a trigger is destroyed outside
	/// the hooks, so its stale key does not linger in the store.
	bool Erase(Key key)
	{
		if (IsNullKey(key))
			return false;
		auto it = entries.find(key);
		if (it == entries.end())
			return false;
		entries.erase(it);
		return true;
	}

	/// Alias for Erase.
	bool Remove(Key key) { return Erase(key); }

	/// Removes every live entry for which the predicate returns true. Returns
	/// the number of removed entries.
	template<typename Predicate>
	std::size_t EraseIf(Predicate predicate)
	{
		std::size_t removed = 0;
		for (auto it = entries.begin(); it != entries.end();)
		{
			if (predicate(it->first))
			{
				it = entries.erase(it);
				++removed;
			}
			else
				++it;
		}
		return removed;
	}

	/// Alias for EraseIf.
	template<typename Predicate>
	std::size_t Prune(Predicate predicate) { return EraseIf(predicate); }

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
