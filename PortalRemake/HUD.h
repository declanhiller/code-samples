#include "UIComponent.h"
#include <string>

class HUD : public UIComponent
{
public:
	HUD(Actor* owner);
	~HUD();

	void Draw(class Shader* shader) override;

	void ShowSubtitle(std::string subtitle);

	void PlayerTakeDamage(float angle);

	void Update(float deltaTime) override;

private:
	class Font* mFont = nullptr;

	class Texture* mTextTexture = nullptr;
	class Texture* mShadowTexture = nullptr;

	const float OFFSET = -325.0f;
	const Vector2 SHADOW_OFFSET = Vector2(2.0f, -2.0f);

	class Texture* mDamageIndicator = nullptr;

	class Texture* mDeadTexture = nullptr;

	float mDamageIndicatorAngle = 0.0f;
	float mDamageIndicatorTimer = 0.0f;
	const float DAMAGE_INDICATOR_TIME = 1.5f;
};