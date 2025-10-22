#include "HUD.h"
#include "Font.h"
#include "Texture.h"
#include "Game.h"
#include "Renderer.h"
#include "Player.h"
#include "HealthComponent.h"

HUD::HUD(Actor* owner)
: UIComponent(owner)
{
	mFont = new Font();
	mFont->Load("Assets/Inconsolata-Regular.ttf");

	mDamageIndicator =
		GetGame()->GetRenderer()->GetTexture("Assets/Textures/UI/DamageIndicator.png");

	GetOwner()->GetComponent<HealthComponent>()->SetOnDamage([this](const Vector3& input) {
		Vector3 direction = input - GetGame()->GetPlayer()->GetWorldPosition();
		direction.z = 0.0f;
		direction.Normalize();
		Vector3 forward = GetGame()->GetPlayer()->GetForwardVector();
		forward.z = 0.0f;
		forward.Normalize();

		float dot = Vector3::Dot(direction, forward);
		float angle = 0.0f;
		if (dot == 1.0f)
		{
			angle = 0.0f;
		}
		else if (dot == -1.0f)
		{
			angle = Math::Pi;
		}
		else
		{
			angle = Math::Acos(dot) * (Vector3::Cross(direction, forward).z > 0 ? 1.0f : -1.0f);
		}
		PlayerTakeDamage(angle);
	});

	mDeadTexture = GetGame()->GetRenderer()->GetTexture("Assets/Textures/UI/DamageOverlay.png");
}

HUD::~HUD()
{

	mFont->Unload();
	delete mFont;
	mFont = nullptr;
}

void HUD::Draw(class Shader* shader)
{
	if (mTextTexture != nullptr)
	{
		Vector2 screenPosition(0.0f, OFFSET + mTextTexture->GetHeight() / 2.0f);
		DrawTexture(shader, mShadowTexture, screenPosition + SHADOW_OFFSET);

		DrawTexture(shader, mTextTexture, screenPosition);
	}

	if (mDamageIndicatorTimer > 0)
	{
		DrawTexture(shader, mDamageIndicator, Vector2::Zero, 1.0f, mDamageIndicatorAngle);
	}

	if (GetGame()->GetPlayer()->GetHealth()->IsDead())
	{
		DrawTexture(shader, mDeadTexture);
	}
}

void HUD::ShowSubtitle(std::string subtitle)
{
	if (mTextTexture != nullptr)
	{
		mTextTexture->Unload();
		delete mTextTexture;
		mTextTexture = nullptr;

		mShadowTexture->Unload();
		delete mShadowTexture;
		mShadowTexture = nullptr;
	}

	if (!subtitle.empty())
	{
		std::string display = "GLaDOS: " + subtitle;
		mTextTexture = mFont->RenderText(display, Color::LightGreen);
		mShadowTexture = mFont->RenderText(display, Color::Black);
	}
}

void HUD::PlayerTakeDamage(float angle)
{
	mDamageIndicatorAngle = angle;
	mDamageIndicatorTimer = DAMAGE_INDICATOR_TIME;
}

void HUD::Update(float deltaTime)
{
	if (mDamageIndicatorTimer > 0.0f)
	{
		mDamageIndicatorTimer -= deltaTime;
	}
}