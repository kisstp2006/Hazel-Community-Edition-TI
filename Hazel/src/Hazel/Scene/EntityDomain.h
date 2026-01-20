#pragma once

#include <stdint.h>

namespace Hazel {

	enum class EntityDomain : uint8_t
	{
		Client = 0, Server = 1, Both = 2
	};

	namespace Utils {

		inline std::string_view EntityDomainToString(EntityDomain entityDomain)
		{
			switch (entityDomain)
			{
				case EntityDomain::Client: return "Client";
				case EntityDomain::Server: return "Server";
				case EntityDomain::Both:   return "Both";
			}

			HZ_CORE_VERIFY(false);
			return "";
		}

		inline EntityDomain EntityDomainFromString(std::string_view string)
		{
			if (string == "Client") return EntityDomain::Client;
			if (string == "Server") return EntityDomain::Server;
			if (string == "Both")   return EntityDomain::Both;

			HZ_CORE_VERIFY(false);
			return EntityDomain::Client;
		}
	}

}
