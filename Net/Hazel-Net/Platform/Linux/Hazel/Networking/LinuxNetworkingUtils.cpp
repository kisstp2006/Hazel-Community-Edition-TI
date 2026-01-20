#include "Hazel/Networking/NetworkingUtils.h"

#include "Hazel/Utilities/StringUtils.h"

#include <cstring>
#include <stdlib.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#include <vector>

namespace Hazel::Net::Utils {

	std::string ResolveDomainName(std::string_view name)
	{
		struct addrinfo hints, *res, *result;
		int errcode;
		char addrstr[100];
		void *ptr;

		memset(&hints, 0, sizeof (hints));
		hints.ai_family = PF_UNSPEC;
		hints.ai_socktype = SOCK_STREAM;
		hints.ai_flags |= AI_CANONNAME;

        bool hasPort = name.find(":") != std::string::npos;
        std::string domain, port;
        if (hasPort)
        {
			std::vector<std::string> domainAndPort = Hazel::Utils::SplitString(name, ':');
			if (domainAndPort.size() != 2)
				return {};
            domain = domainAndPort[0];
            port = domainAndPort[1];
            name = domain;
        }

		errcode = getaddrinfo (name.data(), nullptr, &hints, &result);
		if (errcode != 0)
		{
			perror ("getaddrinfo");
			return {};
		}

		res = result;

		std::string ipAddressResult;

		while (res)
		{
			inet_ntop (res->ai_family, res->ai_addr->sa_data, addrstr, 100);

			switch (res->ai_family)
			{
				case AF_INET:
					ptr = &((struct sockaddr_in *) res->ai_addr)->sin_addr;
				break;
				case AF_INET6:
					ptr = &((struct sockaddr_in6 *) res->ai_addr)->sin6_addr;
				break;
			}
			inet_ntop (res->ai_family, ptr, addrstr, 100);
			//printf ("IPv%d address: %s (%s)\n", res->ai_family == PF_INET6 ? 6 : 4, addrstr, res->ai_canonname);
			ipAddressResult = std::string(addrstr);
			break;
			// res = res->ai_next;
		}

		freeaddrinfo(result);

		return hasPort ? (ipAddressResult + ":" + port) : ipAddressResult;
	}

}