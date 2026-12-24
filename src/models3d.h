/* --------------------------------------------------------------------
EXTREME TUXRACER - Split-Screen Modern 3D Props

Procedural stylized low-poly 3D OpenGL models replacing flat 2D
billboard sprites for trees, shrubs, spinning herrings, slalom flags,
and alpine holiday start/finish archways.
---------------------------------------------------------------------*/

#ifndef MODELS3D_H
#define MODELS3D_H

#include "bh.h"
#include <string>

enum TModel3DType {
	MODEL_SNOWY_PINE = 0,
	MODEL_CHRISTMAS_PINE,
	MODEL_SPRUCE_DARK,
	MODEL_SPRUCE_CEDAR,
	MODEL_BARREN_TREE,
	MODEL_SHRUB,
	MODEL_HERRING,
	MODEL_FLAG,
	MODEL_START_GATE,
	MODEL_FINISH_GATE,
	MODEL_SHADOW_DISC,
	MODEL_HERRING_AURA,
	NUM_MODELS_3D
};

class CModels3D {
private:
	GLuint lists[NUM_MODELS_3D];
	bool initialized;

	void BuildAll();
public:
	CModels3D();
	~CModels3D();

	void Reset();
	void EnsureBuilt();

	TModel3DType ClassifyTree(const std::string& name, std::size_t tree_type_idx) const;
	bool ClassifyItem(const std::string& name, TModel3DType& out_type) const;

	void Draw(TModel3DType type);
};

extern CModels3D Models3D;

#endif
