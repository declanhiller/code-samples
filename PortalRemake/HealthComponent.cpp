#include "HealthComponent.h"

HealthComponent::HealthComponent(Actor* owner, float startingHealth)
: Component(owner)
{
	mHealth = startingHealth;
}

void HealthComponent::TakeDamage(float damage, const Vector3& sourceLocation)
{
	if (!IsDead())
	{
		mHealth -= damage;
		if (mOnDamage)
		{
			mOnDamage(sourceLocation);
		}
		if (IsDead() && mOnDeath)
		{
			mOnDeath();
		}
	}
}