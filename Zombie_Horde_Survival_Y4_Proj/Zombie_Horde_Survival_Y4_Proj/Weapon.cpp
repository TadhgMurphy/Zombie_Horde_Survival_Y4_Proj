#include "Weapon.h"
#include "raymath.h"
#include <cmath>
#include <algorithm>

// Fires new bullets, moves existing ones and removes any that are finished.
void Weapon::Update(float dt, Vector2 muzzlePos, float aimAngleDeg, bool triggerHeld, Rectangle levelBounds)
{
	//m_cooldown = std::max(0.0f, m_cooldown - dt);
	m_cooldown -= dt;
	if (m_cooldown < 0.0f)
		m_cooldown = 0.0f;

	if (triggerHeld && m_cooldown <= 0.0f)
	{
		float rad = aimAngleDeg * DEG2RAD;
		Vector2 dir{ std::cos(rad), std::sin(rad) };


		// Creates the bullets position, velocity, radius, damage, lifetime. Lifetime = range / speed, so the bullet disappears once it has travelled far enough
		m_bullets.push_back({
			muzzlePos,
			Vector2Scale(dir, m_stats.bulletSpeed),
			m_stats.bulletRadius,
			m_stats.damage,
			m_stats.range / m_stats.bulletSpeed
		});
		m_cooldown = 1.0f / m_stats.fireRate;
	}

	for (Bullet& b : m_bullets)
	{
		b.pos = Vector2Add(b.pos, Vector2Scale(b.vel, dt));
		b.life -= dt;
	}

	/*m_bullets.erase(std::remove_if(m_bullets.begin(), m_bullets.end(), [&](const Bullet& b) 
		{ return b.life <= 0.0f || !CheckCollisionPointRec(b.pos, levelBounds);}), m_bullets.end());*/

	// Delete bullets that ran out of life this includes bullets that hit a zombie where the Game sets their life to 0 or that left the level
	std::erase_if(m_bullets, [&](const Bullet& b)
		{
			return b.life <= 0.0f || !CheckCollisionPointRec(b.pos, levelBounds);
		});
}

void Weapon::Draw() const
{
	for (const Bullet& b : m_bullets)
		DrawCircleV(b.pos, b.radius, YELLOW);
}
