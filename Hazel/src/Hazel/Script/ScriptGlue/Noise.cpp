#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Core/Math/Noise.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	Noise* Noise_Constructor(int seed)
	{
		return hnew Noise(seed);
	}

	void Noise_Destructor(Noise* _this)
	{
		hdelete _this;
	}

	float Noise_GetFrequency(Noise* _this) { return _this->GetFrequency(); }
	void Noise_SetFrequency(Noise* _this, float frequency) { _this->SetFrequency(frequency); }

	int Noise_GetFractalOctaves(Noise* _this) { return _this->GetFractalOctaves(); }
	void Noise_SetFractalOctaves(Noise* _this, int octaves) { _this->SetFractalOctaves(octaves); }

	float Noise_GetFractalLacunarity(Noise* _this) { return _this->GetFractalLacunarity(); }
	void Noise_SetFractalLacunarity(Noise* _this, float lacunarity) { _this->SetFractalLacunarity(lacunarity); }

	float Noise_GetFractalGain(Noise* _this) { return _this->GetFractalGain(); }
	void Noise_SetFractalGain(Noise* _this, float gain) { _this->SetFractalGain(gain); }

	float Noise_Get(Noise* _this, float x, float y) { return _this->Get(x, y); }

	void Noise_SetSeed(int seed) { Noise::SetSeed(seed); }
	float Noise_Perlin(float x, float y) { return Noise::PerlinNoise(x, y); }
}
