#include "Player.h"
#include <cmath>
#include <algorithm>
#include "raymath.h"


Player::Player()
{
}

// Handles movement, keeping the player in the level, aiming and shooting.
void Player::Update(float dt, Rectangle levelBounds, Vector2 mouseWorldPos)
{
	//m_invulnTimer = std::max(0.0f, m_invulnTimer - dt);
	m_invulnTimer -= dt;
	if (m_invulnTimer < 0.0f)
	{
		m_invulnTimer = 0.0f;
	}

	Vector2 dir{ 0.0f, 0.0f };
	if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))
	{
		dir.y -= 1.0f;
	}
	if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))
	{
		dir.y += 1.0f;
	}
	if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))
	{
		dir.x -= 1.0f;
	}
	if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT))
	{
		dir.x += 1.0f;
	}

	// Normalise so moving diagonally isn't faster than moving in a straight line
	if (dir.x != 0.0f || dir.y != 0.0f)
	{
		dir = Vector2Normalize(dir);
	}

	m_pos.x += dir.x * m_speed * dt;
	m_pos.y += dir.y * m_speed * dt;

	//m_pos.x = Clamp(m_pos.x, levelBounds.x + m_radius, levelBounds.x + levelBounds.width - m_radius);
	//m_pos.y = Clamp(m_pos.y, levelBounds.y + m_radius, levelBounds.y + levelBounds.height - m_radius);

	float minX = levelBounds.x + m_radius;
	float maxX = levelBounds.x + levelBounds.width - m_radius;
	float minY = levelBounds.y + m_radius;
	float maxY = levelBounds.y + levelBounds.height - m_radius;

	if (m_pos.x < minX)
	{
		m_pos.x = minX;
	}
	if (m_pos.x > maxX)
	{
		m_pos.x = maxX;
	}
	if (m_pos.y < minY)
	{
		m_pos.y = minY;
	}
	if (m_pos.y > maxY)
	{
		m_pos.y = maxY;
	}

	// Angle from the player to the mouse converted from radians to degrees
	m_aimAngle = std::atan2(mouseWorldPos.y - m_pos.y, mouseWorldPos.x - m_pos.x) * RAD2DEG;

	// The muzzle where bullets spawn
	const float barrelLength = 30.0f;
	float rad = m_aimAngle * DEG2RAD;
	Vector2 muzzle{ m_pos.x + std::cos(rad) * barrelLength, m_pos.y + std::sin(rad) * barrelLength };

	m_weapon.Update(dt, muzzle, m_aimAngle, IsMouseButtonDown(MOUSE_LEFT_BUTTON), levelBounds);
}

// Draws the bullets, the gun barrel and the player body.
void Player::Draw() const
{
	m_weapon.Draw();
	
	// Gun barrel: a rectangle rotated to face the aim direction
	DrawRectanglePro({ m_pos.x, m_pos.y, 30.0f, 8.0f }, { 0.0f, 4.0f }, m_aimAngle, LIGHTGRAY);

	//DrawCircleV(m_pos, m_radius, Color{ 70,130,200,255 });
	Color body = Color{ 70,130,200,255 };
	if (m_invulnTimer > 0.0f && ((int)(m_invulnTimer * 20.0f) % 2 == 0))
	{
		body = WHITE;
	}
	DrawCircleV(m_pos, m_radius, body);
}

// Reduces health, then gives a short period of invulnerability so touching a zombie doesn't drain health every single frame.
void Player::TakeDamage(float amount)
{
	if (m_invulnTimer > 0.0f || IsDead())
		return;

	//m_health = std::max(0.0f, m_health - amount);
	m_health -= amount;
	if (m_health < 0.0f)
	{
		m_health = 0.0f;
	}
	m_invulnTimer = invulnDuration;
}

void Player::AddCurrency(int amount)
{
	m_currency += amount;
}

bool Player::SpendCurrency(int amount)
{
	if (m_currency < amount)
	{
		return false;
	}

	m_currency -= amount;
	return true;
}

void Player::UpgradeMaxHealth(float amount)
{
	m_maxHealth += amount;
	m_health += amount;
}

void Player::UpgradeSpeed(float amount)
{
	m_speed += amount;
}