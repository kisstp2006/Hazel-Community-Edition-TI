#pragma once

#include "Hazel/Core/Hash.h"

namespace Hazel::Audio
{
	class CommandID
	{
	public:
		uint32_t ID;

	private:

		friend struct std::hash<CommandID>;
		uint32_t GetID() const noexcept { return ID; };

	public:
		CommandID() : CommandID("") {}
		explicit CommandID(const char* str) { ID = Hash::CRC32(str); }
		static CommandID FromString(const char* sourceString) { return CommandID(sourceString); }

		inline bool operator==(const CommandID& other) const { return ID == other.ID; }
		inline bool operator!=(const CommandID& other) const { return !(*this == other); }
		inline operator uint32_t() const { return GetID(); }

		static CommandID FromUnsignedInt(uint32_t ID)
		{
			CommandID commandID; 
			commandID.ID = ID; 
			return commandID;
		}

		static CommandID InvalidID()
		{ 
			return CommandID("");
		}

		inline bool IsValid() const { return *this != InvalidID(); }
	};
} // namespace Hazel::Audio

namespace std
{
	template<>
	struct hash<Hazel::Audio::CommandID>
	{
		size_t operator()(const Hazel::Audio::CommandID& comm) const noexcept
		{
			static_assert(noexcept(hash<uint32_t>()(comm.GetID())), "hash fuction should not throw");
			return hash<uint32_t>()(comm.GetID());
		}
	};
}
