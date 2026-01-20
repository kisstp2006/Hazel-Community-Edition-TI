#pragma once

#include "Hazel/Renderer/RendererContext.h"

namespace Hazel {

	class NullContext : public RendererContext
	{
	public:
		NullContext() = default;
		virtual ~NullContext() = default;

		virtual void Init() {}
	};

}
