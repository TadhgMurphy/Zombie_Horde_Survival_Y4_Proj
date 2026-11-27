#include "Game.h"
#include "raymath.h"

// Creates the window, sets up the camera and spawns the first zombies.
Game::Game()
{
	InitWindow(window_w, window_h, "Zombie Horde Survival");
	SetTargetFPS(60);

	// Camera starts on the player and is centred on the screen.
	m_camera.target = m_player.GetPosition();

	m_camera.offset = { window_w / 2.0f, window_h / 2.0f };
	m_camera.rotation = 0.0f;
	// Zoom of 0.45 zooms out so more of the level is visible. Changable to add challenge to hide enemy spawns
	m_camera.zoom = 0.45f;
	UpdateCamera();

	/*m_zombies.emplace_back(Vector2{ 100.0f, 100.0f });
	m_zombies.emplace_back(Vector2{ 1900.0f, 100.0f });
	m_zombies.emplace_back(Vector2{ 1000.0f, 1400.0f });*/

	for (int i = 0; i < 5; i++)
	{
		SpawnZombie();
	}
}

Game::~Game()
{
	CloseWindow();
}

void Game::Run()
{
	while (!WindowShouldClose())
	{
		float dt = GetFrameTime();
		if (dt > 0.1f)
			dt = 0.1f;

		Update(dt);
		Render();
	}
}

void Game::Update(float dt)
{
	//(void)dt;
	switch (m_state)
	{
	case GameState::Playing:
	{
		if (IsKeyPressed(KEY_U))
		{
			m_state = GameState::Upgrading;
			break;
		}

		Vector2 mouseWorld = GetScreenToWorld2D(GetMousePosition(), m_camera);
		m_player.Update(dt, m_level.GetBounds(), mouseWorld);

		for (Zombie& z : m_zombies)
			z.Update(dt, m_player.GetPosition());

		SeparateZombies();
		HandleCollisions();

		//m_zombies.erase(std::remove_if(m_zombies.begin(), m_zombies.end(), [](const Zombie& z) { return !z.IsAlive(); }), m_zombies.end());
		// Remove dead zombies from the level
		std::erase_if(m_zombies, [](const Zombie& z)
		{
			return !z.IsAlive();
		});

		// Spawn a new zombie every 1.5 seconds with up to a max of 10 in the level at the one time
		m_spawnTimer -= dt;
		if (m_spawnTimer <= 0.0f && m_zombies.size() < 10)
		{
			SpawnZombie();
			m_spawnTimer = 1.5f;
		}

		UpdateCamera();

		if (m_player.IsDead())
		{
			m_state = GameState::GameOver;
		}

		//m_camera.target = m_player.GetPosition();
		break;
	}
	case GameState::Upgrading:
		UpdateUpgradeMenu();
		break;
	case GameState::GameOver:
		if (IsKeyPressed(KEY_R))
			Restart();
		break;
	}
}

void Game::Render()
{
	BeginDrawing();
	ClearBackground(Color{ 15,15,15,255 });

	BeginMode2D(m_camera);
	m_level.Draw();

	
	for (const Zombie& z : m_zombies)
	{
		z.Draw();
		//std::cout << "Enemy Spawned\n";
	}

	m_player.Draw();
	EndMode2D();

	DrawHUD();

	if (m_state == GameState::Upgrading)
	{
		DrawUpgradeMenu();
	}

	DrawFPS(10, 10);
	EndDrawing();
}

void Game::UpdateCamera()
{
	Rectangle bounds = m_level.GetBounds();

	Vector2 playerPos = m_player.GetPosition();

	float halfW = window_w / (2.0f * m_camera.zoom);
	float halfH = window_h / (2.0f * m_camera.zoom);

	float minX = bounds.x + halfW;
	float maxX = bounds.x + bounds.width - halfW;

	float minY = bounds.y + halfH;
	float maxY = bounds.y + bounds.height - halfH;

	/*if (minX > maxX)
		playerPos.x = bounds.x + bounds.width / 2.0f;
	else
		playerPos.x = Clamp(playerPos.x, minX, maxX);

	if (minY > maxY)
		playerPos.y = bounds.y + bounds.height / 2.0f;
	else
		playerPos.y = Clamp(playerPos.y, minY, maxY);*/

	if (minX > maxX)
	{
		playerPos.x = bounds.x + bounds.width / 2.0f;
	}
	else
	{
		if (playerPos.x < minX)
		{
			playerPos.x = minX;
		}

		if (playerPos.x > maxX)
		{
			playerPos.x = maxX;
		}
	}

	if (minY > maxY)
	{
		playerPos.y = bounds.y + bounds.height / 2.0f;
	}
	else
	{
		if (playerPos.y < minY)
		{
			playerPos.y = minY;
		}

		if (playerPos.y > maxY)
		{
			playerPos.y = maxY;
		}
	}

	m_camera.target = playerPos;
}

// Spawns one zombie on a random edge of the level (top, bottom, left or right).
void Game::SpawnZombie()
{
	Rectangle b = m_level.GetBounds();
	const float margin = 30.0f;
	Vector2 pos{};

	switch (GetRandomValue(0, 3))
	{
	case 0: 
		pos = { (float)GetRandomValue((int)b.x, (int)(b.x + b.width)), b.y + margin }; 
		break;
	case 1: 
		pos = { (float)GetRandomValue((int)b.x, (int)(b.x + b.width)), b.y + b.height - margin }; 
		break;
	case 2: 
		pos = { b.x + margin, (float)GetRandomValue((int)b.y, (int)(b.y + b.height)) }; 
		break;
	default: 
		pos = { b.x + b.width - margin, (float)GetRandomValue((int)b.y, (int)(b.y + b.height)) }; 
		break;
	}

	m_zombies.emplace_back(pos);
}

// Stops zombies stacking on top of each other by pushing overlapping pairs apart.
void Game::SeparateZombies()
{
	for (size_t i = 0; i < m_zombies.size(); i++)
	{
		for (size_t j = i + 1; j < m_zombies.size(); j++)
		{
			Vector2 a = m_zombies[i].GetPosition();
			Vector2 b = m_zombies[j].GetPosition();

			float minDist = m_zombies[i].GetRadius() + m_zombies[j].GetRadius();

			Vector2 diff = Vector2Subtract(a, b);
			float dist = Vector2Length(diff);
			if (dist < minDist && dist > 0.001f)
			{
				// Move each zombie half of the overlap, in opposite directions
				Vector2 push = Vector2Scale(Vector2Normalize(diff), (minDist - dist) * 0.5f);
				m_zombies[i].SetPosition(Vector2Add(a, push));
				m_zombies[j].SetPosition(Vector2Subtract(b, push));
			}
		}
	}
}

void Game::HandleCollisions()
{
	for (Bullet& bullet : m_player.GetWeapon().GetBullets())
	{
		for (Zombie& z : m_zombies)
		{
			if (!z.IsAlive())
			{
				continue;
			}
			if (CheckCollisionCircles(bullet.pos, bullet.radius, z.GetPosition(), z.GetRadius()))
			{
				bool wasAlive = z.IsAlive();

				z.TakeDamage(bullet.damage);

				if (wasAlive && !z.IsAlive())
				{
					m_player.AddCurrency(10);
				}

				// Setting life to 0 makes the weapon delete the bullet next update and bullet can only hit one zombie at a time
				bullet.life = 0.0f;
				break;
			}
		}
	}

	for (const Zombie& z : m_zombies)
	{
		if (CheckCollisionCircles(m_player.GetPosition(), m_player.GetRadius(), z.GetPosition(), z.GetRadius()))
		{
			m_player.TakeDamage(z.GetDamage());
		}
	}
}

// Draws the on-screen UI: health bar, coin count and the Game Over screen.
void Game::DrawHUD() const
{
	// Health bar position and size
	const int x = 10, y = 40, w = 250, h = 25;
	float pct = m_player.GetHealth() / m_player.GetMaxHealth();

	DrawRectangle(x, y, w, h, Color{ 60, 0, 0, 255 }); // Dark red background
	DrawRectangle(x, y, (int)(w * pct), h, RED); // Red fill based on health
	DrawRectangleLines(x, y, w, h, WHITE); // White outline
	DrawText(TextFormat("%d / %d", (int)m_player.GetHealth(), (int)m_player.GetMaxHealth()), x + 8, y + 3, 18, WHITE);
	DrawText(TextFormat("Coins: %d", m_player.GetCurrency()), 10, 74, 22, GOLD);

	// Dark overlay and text when the player has died
	if (m_state == GameState::GameOver)
	{
		DrawRectangle(0, 0, window_w, window_h, Color{ 0, 0, 0, 160 });
		const char* title = "GAME OVER";
		const char* hint = "Press R to restart";
		
		// MeasureText is used to centre the text horizontally
		DrawText(title, (window_w - MeasureText(title, 60)) / 2, window_h / 2 - 50, 60, RED);
		DrawText(hint, (window_w - MeasureText(hint, 24)) / 2, window_h / 2 + 20, 24, WHITE);
	}
}

void Game::Restart()
{
	m_player = Player(); // Fresh player: full health, no coins, default upgrades
	m_zombies.clear();
	m_spawnTimer = 0.0f;
	for (int i = 0; i < 5; i++)
	{
		SpawnZombie();
	}
	m_state = GameState::Playing;
}

void Game::UpdateUpgradeMenu()
{
	if (IsKeyPressed(KEY_U))
	{
		m_state = GameState::Playing;
		return;
	}

	// SpendCurrency returns false if the player can't afford it so the upgrade is only applied when the purchase succeeds.
	if (IsKeyPressed(KEY_ONE))
	{
		if (m_player.SpendCurrency(50))
		{
			m_player.UpgradeMaxHealth(20.0f);
		}
	}
	if (IsKeyPressed(KEY_TWO))
	{
		if (m_player.SpendCurrency(40))
		{
			m_player.UpgradeSpeed(25.0f);
		}
	}
	if (IsKeyPressed(KEY_THREE))
	{
		if (m_player.SpendCurrency(60))
		{
			m_player.GetWeapon().Stats().damage += 5.0f;
		}
	}
	if (IsKeyPressed(KEY_FOUR))
	{
		if (m_player.SpendCurrency(75))
		{
			m_player.GetWeapon().Stats().fireRate += 1.0f;
		}
	}
	if (IsKeyPressed(KEY_FIVE))
	{
		if (m_player.SpendCurrency(40))
		{
			m_player.GetWeapon().Stats().range += 100.0f;
		}
	}
}

void Game::DrawUpgradeMenu() const
{
	DrawRectangle(0, 0, window_w, window_h, Color{ 0, 0, 0, 200 });

	const int menuX = 340;
	const int menuY = 100;
	const int menuW = 600;
	const int menuH = 520;

	DrawRectangle(menuX, menuY, menuW, menuH, BLUE);

	const char* title = "PLAYER UPGRADES";

	DrawText(title, menuX + (menuW - MeasureText(title, 35)) / 2, menuY + 25, 35, WHITE);

	DrawText(TextFormat("Coins: %d", m_player.GetCurrency()), menuX + 30, menuY + 85, 25, GOLD);

	DrawText("1. Maximum Health +20", menuX + 30, menuY + 145, 22, WHITE);
	DrawText("Cost: 50 coins", menuX + 60, menuY + 175, 18, GOLD);

	DrawText("2. Movement Speed +25", menuX + 30, menuY + 220, 22, WHITE);
	DrawText("Cost: 40 coins", menuX + 60, menuY + 250, 18, GOLD);

	DrawText("3. Weapon Damage +5", menuX + 30, menuY + 295, 22, WHITE);
	DrawText("Cost: 60 coins", menuX + 60, menuY + 325, 18, GOLD);

	DrawText("4. Fire Rate +1", menuX + 30, menuY + 370, 22, WHITE);
	DrawText("Cost: 75 coins", menuX + 60, menuY + 400, 18, GOLD);

	DrawText("5. Weapon Range +100", menuX + 30, menuY + 445, 22, WHITE);
	DrawText("Cost: 40 coins", menuX + 60, menuY + 475, 18, GOLD);

	const char* hint = "Press U ";

	DrawText(hint, menuX + (menuW - MeasureText(hint, 20)) / 2, menuY + menuH - 30, 20, LIGHTGRAY);
}
