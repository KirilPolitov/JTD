#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include "TileMap.hpp"
#include "Enemy.hpp"
#include "MapDisplay.hpp"
#include "Tower.hpp"
#include "WaveManager.hpp"
#include "Explosion.hpp"
#include "AudioEngine.hpp"
//#include "json.hpp"

#ifdef _WIN32
#pragma comment(linker, "/SUBSYSTEM:windows /ENTRY:mainCRTStartup")
#endif

enum class gameState { //add more states as needed
	menu,
	game,
	settings,
	mapSelect,
	endScreen
};

int main() {
	srand(time(0));
	sf::VideoMode videoMode({ 1152, 1024 });
	sf::RenderWindow window(videoMode, "JTD");
	//window.setFramerateLimit(60); //temporary, for testing purposes
	window.setVerticalSyncEnabled(true); //temporary
	std::filesystem::path exePath = std::filesystem::current_path();
	std::filesystem::path tilesetPath = std::filesystem::current_path() / "textures/tileset.png";
	sf::Font font(exePath / "fonts/AppleGaramond.ttf");
#pragma region game
	int spawnTile = 158; //temp
	std::array<int, 256> tiles = {
		157,157,157,157,157,157,157,157,157,157,157,157,157,157,157,157,
		157,157,157,157,158,158,158,158,158,157,157,157,157,157,157,157,
		158,158,158,157,158,157,157,157,158,157,157,157,157,157,157,157,
		157,157,158,157,158,157,157,158,158,157,157,157,157,157,157,157,
		157,157,158,158,158,157,157,158,157,157,157,157,157,157,157,157,
		157,157,157,157,157,157,157,158,157,157,157,157,157,157,157,157,
		157,157,157,157,157,157,157,158,158,158,158,158,158,158,157,157,
		157,157,157,157,157,157,157,157,157,157,157,157,157,158,157,157,
		157,157,157,157,157,157,157,157,157,157,157,157,157,158,157,157,
		157,157,157,157,158,158,158,158,158,158,157,157,157,158,157,157,
		157,157,157,157,158,157,157,157,157,158,157,157,157,158,157,157,
		158,158,158,158,158,157,157,157,157,158,158,158,158,158,157,157,
		157,157,157,157,157,157,157,157,157,157,157,157,157,157,157,157,
		157,157,157,157,157,157,157,157,157,157,157,157,157,157,157,157,
		157,157,157,157,157,157,157,157,157,157,157,157,157,157,157,157,
		157,157,157,157,157,157,157,157,157,157,157,157,157,157,157,157
		};
	std::array<int, 256> secondaryTiles = {
		134,-1,136,-1,-1,132,-1,-1,135,-1,-1,-1,-1,-1,-1,-1,
		-1,-1,-1,-1,-1,20,-1,-1,-1,134,-1,-1,-1,-1,-1,134,
		-1,21,-1,-1,-1,-1,-1,-1,19,-1,-1,-1,-1,135,-1,-1,
		-1,132,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
		-1,-1,20,-1,-1,-1,-1,-1,137,-1,-1,132,137,-1,-1,-1,
		-1,-1,-1,-1,-1,-1,-1,21,-1,-1,-1,-1,-1,-1,-1,-1,
		-1,-1,135,-1,-1,-1,134,-1,-1,-1,-1,20,-1,-1,-1,-1,
		134,-1,-1,-1,-1,-1,-1,-1,136,-1,-1,-1,-1,-1,-1,135,
		-1,-1,-1,-1,-1,-1,-1,-1,-1,132,-1,-1,-1,19,-1,-1,
		-1,-1,-1,132,20,-1,-1,21,-1,-1,-1,-1,-1,-1,-1,-1,
		-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,137,-1,-1,134,-1,
		-1,21,-1,-1,-1,-1,-1,-1,-1,-1,19,-1,-1,20,-1,-1,
		136,-1,-1,-1,-1,-1,-1,-1,134,-1,-1,-1,-1,-1,-1,-1,
		-1,132,-1,-1,135,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
		-1,-1,-1,-1,-1,134,-1,-1,-1,-1,132,-1,-1,-1,-1,132,
		-1,137,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,134,136
	};
	sf::View view(sf::FloatRect({ 0, 0 }, { 1152, 1024 }));
	window.setView(view);
	TileMap tileMap;
	if (!tileMap.load(tilesetPath, sf::Vector2u(64, 64), tiles.data(), 16, 16)) {
		return -1;
	}
	TileMap secondaryTileMap;
	if (!secondaryTileMap.load(tilesetPath, sf::Vector2u(64, 64), secondaryTiles.data(), 16, 16)) {
		return -1;
	}
	sf::Texture tileSet;
	if (!tileSet.loadFromFile(tilesetPath)) {
		return -1;
	}
	std::filesystem::path mapSelectPath = exePath / "textures" / "MapSelect.png";
	sf::IntRect tileRect({ 18 * 64, 11 * 64 }, { 64, 64 });
	//enemy.printDebug();
	Tower tower(type::turret, tileSet, { 0, 0 });
	std::vector<Tower> towers;
	towers.reserve(8);
	sf::CircleShape rangeIndicator;
	rangeIndicator.setOrigin(rangeIndicator.getGeometricCenter());
	rangeIndicator.setFillColor(sf::Color(0, 0, 0, 100));
	sf::RectangleShape selectionIndicator({128, 128});
	selectionIndicator.setFillColor(sf::Color::Transparent);
	selectionIndicator.setOutlineColor(sf::Color::Black);
	selectionIndicator.setOutlineThickness(5);
	sf::RectangleShape startWave({100, 50});
	startWave.setFillColor(sf::Color::White);
	startWave.setOrigin({startWave.getSize().x / 2, startWave.getSize().y / 2});
	startWave.setPosition({1024+(128/2), 1024-35});
	startWave.setOutlineColor(sf::Color::Black);
	startWave.setOutlineThickness(5);
	bool renderSelectionIndicator = false;
	bool towerSelected = false;
	sf::RectangleShape unselect({100, 50});
	unselect.setFillColor(sf::Color::Yellow);
	unselect.setOrigin({unselect.getSize().x / 2, unselect.getSize().y / 2});
	unselect.setPosition({1024-(128/2), 1024-35});
	unselect.setOutlineColor(sf::Color::Black);
	unselect.setOutlineThickness(5);
	sf::RectangleShape pauseButton({100, 50});
	pauseButton.setFillColor(sf::Color::White);
	pauseButton.setOutlineColor(sf::Color::Black);
	pauseButton.setOutlineThickness(5);
	pauseButton.setOrigin({pauseButton.getSize().x / 2, pauseButton.getSize().y / 2});
	pauseButton.setPosition({1024+(128/2), 1024-100});
	sf::RectangleShape resumeButton({200, 50});
	resumeButton.setFillColor(sf::Color::Blue);
	resumeButton.setOutlineColor(sf::Color::White);
	resumeButton.setOutlineThickness(5);
	resumeButton.setOrigin({resumeButton.getSize().x / 2, resumeButton.getSize().y / 2});
	resumeButton.setPosition({ window.getSize().x / 2.0f, window.getSize().y / 2.0f });
	bool isPaused = false;
	sf::RectangleShape sideBar({128, 1024});
	sideBar.setFillColor(sf::Color(156, 118, 84));
	sideBar.setPosition({1024, 0});
	std::vector<Projectile> turretProjectiles;
	turretProjectiles.reserve(16);
	std::vector<Projectile> rocketProjectiles;
	rocketProjectiles.reserve(16);
	std::vector<Projectile> railgunProjectiles;
	railgunProjectiles.reserve(16);
	std::vector<Enemy> enemies;
	enemies.reserve(8);
	bool waveIsActive = false;
	int activeWaveIndex = 0;
	std::vector<Wave> waves;
	waves.reserve(8);
	//waves.push_back(Wave(std::vector<WaveChunk>{{ EnemyType::heavyArmored, 1, 2.f }}, { 0, 2 }, tileSet));
	//waves.push_back(Wave(std::vector<WaveChunk>{{EnemyType::tank, 10, 0.4f}},{0,2}, tileSet));
	waves.push_back(Wave(std::vector<WaveChunk>{{ EnemyType::normal, 5, 2.f }}, { 0, 2 }, tileSet));
	waves.push_back(Wave(std::vector<WaveChunk>{{ EnemyType::tank, 1, 1.f }, { EnemyType::normal, 5, 1.f }}, { 0, 2 }, tileSet));
	waves.push_back(Wave(std::vector<WaveChunk>{{ EnemyType::tank, 1, 1.f }, { EnemyType::normal, 1, 1.f }, { EnemyType::tank, 1, 1.f }, { EnemyType::normal, 1, 1.f }, { EnemyType::tank, 1, 1.f }}, { 0, 2 }, tileSet));
	waves.push_back(Wave(std::vector<WaveChunk>{{ EnemyType::tank, 8, 1.f }}, { 0, 2 }, tileSet));
	waves.push_back(Wave(std::vector<WaveChunk>{{ EnemyType::tank, 15, 0.5f }}, { 0, 2 }, tileSet));
	waves.push_back(Wave(std::vector<WaveChunk>{{ EnemyType::tank, 5, 1.f }, { EnemyType::armored, 5, 2.f }}, { 0, 2 }, tileSet));
	waves.push_back(Wave(std::vector<WaveChunk>{{ EnemyType::armored, 1, 2.f }, { EnemyType::heavyArmored, 1, 2.f }, { EnemyType::armored, 1, 2.f }}, { 0, 2 }, tileSet));
	waves.push_back(Wave(std::vector<WaveChunk>{{ EnemyType::heavyArmored, 5, 2.f }}, { 0, 2 }, tileSet));

	std::vector<Explosion> explosions;
	explosions.reserve(8);
	sf::Texture explosionTexture;
	if (!explosionTexture.loadFromFile(exePath / "textures" / "Explosion.png")) {
		return -1;
	}
	std::vector<Explosion> deathExplosions;
	deathExplosions.reserve(8);
	/*
	std::vector<sf::Sprite> explosionSprites;
	explosionSprites.reserve(8);*/
	//Wave wave1(std::vector<WaveChunk>{{ EnemyType::normal, 5, 2.f }}, { 0, 2 }, tileSet);
	//enemies.emplace_back(Enemy(tileSet, { 0, 2 }, EnemyType::tank));
	//enemies[0].setTextureRect(tileRect);
	int currency = 5;
	int lives = 10;
	sf::Text currencyText(font);
	currencyText.setCharacterSize(48);
	currencyText.setFillColor(sf::Color::Black);
	currencyText.setPosition({ 10, 10 });
	sf::Text livesText(font);
	livesText.setCharacterSize(48);
	livesText.setFillColor(sf::Color::Black);
	livesText.setOrigin({ livesText.getLocalBounds().size.x, 0 });
	livesText.setPosition({ 1024 - 10, 10 });
	sf::Text waveText(font);
	waveText.setCharacterSize(48);
	waveText.setFillColor(sf::Color::Black);
	waveText.setPosition({ 10, 60 });
	sf::Text endScreenText(font);
	endScreenText.setCharacterSize(96);
	endScreenText.setFillColor(sf::Color::White);
#pragma endregion
#pragma region menu
	sf::Texture logoTexture;
	if (!logoTexture.loadFromFile(std::filesystem::current_path() / "textures/logo.png")) {
		return -1;
	}
	sf::Sprite logoSprite(logoTexture);
	sf::RectangleShape buttonMapSelect({ 200, 50 });
	logoSprite.setOrigin(logoSprite.getLocalBounds().size / 2.0f);
	logoSprite.setPosition({ window.getSize().x / 2.0f, window.getSize().y / 4.0f });
	buttonMapSelect.setFillColor(sf::Color::Blue);
	buttonMapSelect.setOutlineThickness(5.f);
	buttonMapSelect.setOutlineColor(sf::Color::White);
	buttonMapSelect.setOrigin(buttonMapSelect.getSize() / 2.0f);
	buttonMapSelect.setPosition({ window.getSize().x / 2.0f, window.getSize().y / 2.0f });
	sf::Text mapSelectText(font);
	mapSelectText.setString("Select Map");
	mapSelectText.setCharacterSize(24);
	mapSelectText.setOrigin({mapSelectText.getLocalBounds().size.x / 2.0f, mapSelectText.getLocalBounds().size.y / 2.0f});
	mapSelectText.setPosition(buttonMapSelect.getPosition());
	mapSelectText.setFillColor(sf::Color::White);
	sf::RectangleShape darkener({1152, 1024});
	darkener.setPosition({0, 0});
	darkener.setFillColor(sf::Color(0, 0, 0, 220));
#pragma endregion
	sf::Clock clock;
	gameState gameState = gameState::menu;
	std::array <int, 6> mapSelectTiles = {
		0, 1, 2,
		3, 4, 5
	};
	MapDisplay mapSelectDisplay;
	float scale = 4.2f;
	mapSelectDisplay.load(mapSelectPath, { 64, 64 }, mapSelectTiles.data(), 3, 2, scale);
	std::array <int, 3> sideTowerTiles = {0, 1, 2};
	TileMap sideTowers;
	std::filesystem::path sideTowersPath = exePath / "textures" / "towers.png";
	sideTowers.load(sideTowersPath, {64, 64}, sideTowerTiles.data(), 1, 3, {1024, 0}, 2.f);
	sf::Text turretText(font);
	turretText.setCharacterSize(48);
	turretText.setFillColor(sf::Color::Black);
	turretText.setString("$5");
	turretText.setOrigin(turretText.getLocalBounds().size / 2.0f);
	turretText.setPosition({ 1088, 1*128 - 35 });
	sf::Text rocketText(font);
	rocketText.setCharacterSize(48);
	rocketText.setFillColor(sf::Color::Black);
	rocketText.setString("$10");
	rocketText.setOrigin(rocketText.getLocalBounds().size / 2.0f);
	rocketText.setPosition({ 1088, 2*128 - 35 });
	sf::Text railText(font);
	railText.setCharacterSize(48);
	railText.setFillColor(sf::Color::Black);
	railText.setString("$20");
	railText.setOrigin(railText.getLocalBounds().size / 2.0f);
	railText.setPosition({ 1088, 3*128 - 35 });
	sf::Text startWaveText(font);
	startWaveText.setCharacterSize(20);
	startWaveText.setFillColor(sf::Color::Black);
	startWaveText.setString("START WAVE");
	startWaveText.setOrigin(startWaveText.getLocalBounds().size / 2.0f);
	startWaveText.setPosition(startWave.getPosition());
	sf::Text pauseText(font);
	pauseText.setCharacterSize(20);
	pauseText.setFillColor(sf::Color::Black);
	pauseText.setString("PAUSE");
	pauseText.setOrigin(pauseText.getLocalBounds().size / 2.0f);
	pauseText.setPosition(pauseButton.getPosition());
	sf::Text resumeText(font);
	resumeText.setCharacterSize(24);
	resumeText.setFillColor(sf::Color::White);
	resumeText.setString("RESUME");
	resumeText.setOrigin(resumeText.getLocalBounds().size / 2.0f);
	resumeText.setPosition(resumeButton.getPosition());
	sf::Text unselectText(font);
	unselectText.setCharacterSize(20);
	unselectText.setFillColor(sf::Color::Black);
	unselectText.setString("Unselect");
	unselectText.setOrigin(unselectText.getLocalBounds().size / 2.0f);
	unselectText.setPosition(unselect.getPosition());
	std::jthread musicThread(MusicThread);
	while (window.isOpen()) {
		float deltaTime = clock.restart().asSeconds();
		while (std::optional<sf::Event> opt = window.pollEvent()) {
			sf::Event event = *opt;
			if (event.is<sf::Event::Closed>()) {
				stopSound.store(true);
				window.close();
			}
			if (gameState == gameState::menu) {
				if (event.is<sf::Event::MouseMoved>()) {
					sf::Vector2f mousePos = window.mapPixelToCoords({ sf::Mouse::getPosition(window) });
					if (buttonMapSelect.getGlobalBounds().contains(mousePos)) {
						buttonMapSelect.setFillColor(sf::Color::Red);
					}
					else {
						buttonMapSelect.setFillColor(sf::Color::Blue);
					}
				}
				if (event.is<sf::Event::MouseButtonPressed>()) {
					if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
						sf::Vector2f mousePos = window.mapPixelToCoords({ sf::Mouse::getPosition(window) });
						if (buttonMapSelect.getGlobalBounds().contains(mousePos)) {
							gameState = gameState::mapSelect;
						}
					}
				}
			}
			else if (gameState == gameState::mapSelect) {
				if (event.is<sf::Event::MouseButtonPressed>()) {
					if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
						sf::Vector2f mousePos = window.mapPixelToCoords({ sf::Mouse::getPosition(window) });
						//fix this to work with the scale of the map display, and also account for the offset of the map display
						int horizontalIndex = static_cast<int>(mousePos.x / (64.0f * scale + 20 * scale));
						int verticalIndex = static_cast<int>(mousePos.y / (64.0f * scale + 20 * scale));
						//std::cout << "Mouse clicked at: " << mousePos.x << ", " << mousePos.y << std::endl << "Horizontal Index: " << horizontalIndex << ", Vertical Index: " << verticalIndex << std::endl;
						if (horizontalIndex < 0 || horizontalIndex >= 3 || verticalIndex < 0 || verticalIndex >= 2 || mousePos.x < 20 * scale || mousePos.y < 20 * scale ||
						mousePos.x < horizontalIndex * 64 * scale + 20 * scale + (20 * horizontalIndex) * scale || mousePos.y < verticalIndex * 64 * scale + 20 * scale + (20 * verticalIndex) * scale) {
							continue;
						}
						int index = verticalIndex * 3 + horizontalIndex;
						int selectedTile = mapSelectTiles[index];
						// load map from json into map array and switch game state to game
						//temporary code ahead
						gameState = gameState::game;
						isInGame.store(true);
					}
				}
			}
			else if (gameState == gameState::game) {//make all inputs conditional on if its paused determine which ones to keep and make escape function as a resume and pause
				if (event.is<sf::Event::MouseMoved>()) {
					sf::Vector2f mousePos = window.mapPixelToCoords({ sf::Mouse::getPosition(window) });
					if (resumeButton.getGlobalBounds().contains(mousePos) && isPaused) {
						resumeButton.setFillColor(sf::Color::Red);
					}
					else {
						resumeButton.setFillColor(sf::Color::Blue);
					}
					if (pauseButton.getGlobalBounds().contains(mousePos) && !isPaused) {
						pauseButton.setFillColor(sf::Color::Yellow);
					}
					else {
						pauseButton.setFillColor(sf::Color::White);
					}
					if (startWave.getGlobalBounds().contains(mousePos) && !isPaused) {
						startWave.setFillColor(sf::Color::Yellow);
					}
					else {
						startWave.setFillColor(sf::Color::White);
					}
					if (unselect.getGlobalBounds().contains(mousePos) && !isPaused) {
						unselect.setFillColor(sf::Color::Red);
					}
					else {
						unselect.setFillColor(sf::Color::Yellow);
					}
				}
				if (event.is<sf::Event::KeyPressed>()) {
					bool pauseEvent = false;
					if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape) && isPaused) {
						isPaused = false;
						pauseEvent = true;
					}
					if (!isPaused) {
						if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Num1) && !tower.isActive()) {
							tower.reset(type::turret, window.mapPixelToCoords({ sf::Mouse::getPosition(window) }));
							tower.toggleActive();
							rangeIndicator.setRadius(tower.getRange());
							rangeIndicator.setOrigin(rangeIndicator.getGeometricCenter());
							towerSelected = false;
						}
						if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Num2) && !tower.isActive()) {
							tower.reset(type::rocket, window.mapPixelToCoords({ sf::Mouse::getPosition(window) }));
							tower.toggleActive();
							rangeIndicator.setRadius(tower.getRange());
							rangeIndicator.setOrigin(rangeIndicator.getGeometricCenter());
							towerSelected = false;
						}
						if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Num3) && !tower.isActive()) {
							tower.reset(type::railgun, window.mapPixelToCoords({ sf::Mouse::getPosition(window) }));
							tower.toggleActive();
							rangeIndicator.setRadius(tower.getRange());
							rangeIndicator.setOrigin(rangeIndicator.getGeometricCenter());
							towerSelected = false;
						}
						if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape) && tower.isActive())
							tower.toggleActive();
						else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape) && towerSelected) {
							towerSelected = false;
						}
						else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape) && !pauseEvent) {
							isPaused = true;
							startWave.setFillColor(sf::Color::White);
							pauseButton.setFillColor(sf::Color::White);
						}
						if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space) && !waveIsActive && activeWaveIndex < waves.size()) {
							waveIsActive = true;
						}
					}
				}
				if (event.is<sf::Event::FocusLost>() && tower.isActive()) {
					tower.toggleActive();
				}
				if (event.is<sf::Event::MouseButtonPressed>()) {
					if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
						//std::cout << "pressed at " << sf::Mouse::getPosition().x << " " << sf::Mouse::getPosition().y << std::endl;
						//std::cout << "Tower at " << static_cast<int>(tower.getPosition().x) / 64 << " " << static_cast<int>(tower.getPosition().y) / 64 << std::endl;
						if (!isPaused) {
							if (sf::Mouse::getPosition(window).x > 1024 && sf::Mouse::getPosition(window).y < sideTowerTiles.size() * 128.f) {
								int y = window.mapPixelToCoords(sf::Mouse::getPosition(window)).y / 128;
								switch (y) {
									case 0:
										tower.reset(type::turret, window.mapPixelToCoords({ sf::Mouse::getPosition(window) }));
										tower.toggleActive();
										rangeIndicator.setRadius(tower.getRange());
										rangeIndicator.setOrigin(rangeIndicator.getGeometricCenter());
										break;
									case 1:
										tower.reset(type::rocket, window.mapPixelToCoords({ sf::Mouse::getPosition(window) }));
										tower.toggleActive();
										rangeIndicator.setRadius(tower.getRange());
										rangeIndicator.setOrigin(rangeIndicator.getGeometricCenter());
										break;
									case 2:
										tower.reset(type::railgun, window.mapPixelToCoords({ sf::Mouse::getPosition(window) }));
										tower.toggleActive();
										rangeIndicator.setRadius(tower.getRange());
										rangeIndicator.setOrigin(rangeIndicator.getGeometricCenter());
										break;
								}
								towerSelected = false;
							}
							else if (sf::Mouse::getPosition(window).x > 1024 && !waveIsActive && activeWaveIndex < waves.size()) {
								if (startWave.getGlobalBounds().contains(window.mapPixelToCoords(sf::Mouse::getPosition(window)))) {
									waveIsActive = true;
								}
							}
							if (sf::Mouse::getPosition(window).x > 1024) {
								if (pauseButton.getGlobalBounds().contains(window.mapPixelToCoords(sf::Mouse::getPosition(window)))) {
									isPaused = true;
									towerSelected = false;
									if (tower.isActive()) {
										tower.toggleActive();
									}
									startWave.setFillColor(sf::Color::White);
									pauseButton.setFillColor(sf::Color::White);
								}
							}
							else if (unselect.getGlobalBounds().contains(window.mapPixelToCoords(sf::Mouse::getPosition(window)))) {
								if (towerSelected)
									towerSelected = false;
								if (tower.isActive())
									tower.toggleActive();
							}
							else if (tower.isActive()) {
								if (tower.place(tower.getPosition(), tiles.data(), spawnTile, towers, currency)) {
									tower.setAlpha(1);
									tower.setRed(1);
									tower.setState(state::ready);
									towers.push_back(tower);
									tower.toggleActive();
									tower.setAlpha(0.7f);
									tower.setState(state::held);
									switch (tower.getType()) {
										case type::turret:
											currency -= 5;
											break;
										case type::rocket:
											currency -= 10;
											break;
										case type::railgun:
											currency -= 20;
											break;
									}
								}
								else tower.setRed(0.5f);
							}
							else {
								for (Tower& tower : towers) {
									if (sf::Vector2f(tower.getPosition().x - sf::Mouse::getPosition(window).x, tower.getPosition().y - sf::Mouse::getPosition(window).y).lengthSquared() < 15*15) {
										rangeIndicator.setRadius(tower.getRange());
										rangeIndicator.setOrigin(rangeIndicator.getGeometricCenter());
										rangeIndicator.setPosition(tower.getPosition());
										towerSelected = true;
									}
								}
							}
						}
						else {
							// pause menu logic here
							if (resumeButton.getGlobalBounds().contains(window.mapPixelToCoords(sf::Mouse::getPosition(window)))) {
								isPaused = false;
							}
						}
					}
				}
			}
		}
		switch (gameState) {
			case gameState::menu:
				window.clear(sf::Color::Black);
				window.setView(sf::View(sf::FloatRect{{0, 0}, {1024, 896}}));
				window.draw(tileMap);
				window.draw(secondaryTileMap);
				window.setView(view);
				window.draw(darkener);
				window.draw(logoSprite);
				window.draw(buttonMapSelect);
				window.draw(mapSelectText);
				break;
			case gameState::mapSelect:
				window.clear(sf::Color::Black);
				window.setView(sf::View(sf::FloatRect{{0, 0}, {1024, 896}}));
				window.draw(tileMap);
				window.draw(secondaryTileMap);
				window.setView(view);
				window.draw(darkener);
				window.draw(mapSelectDisplay);
				break;
			case gameState::endScreen:
				window.clear(sf::Color::Black);
				window.draw(endScreenText);
				break;
			case gameState::game:
				if (sf::Mouse::getPosition(window).x > 1024 && sf::Mouse::getPosition(window).y < sideTowerTiles.size() * 128.f && !isPaused) {
					renderSelectionIndicator = true;
					float yCoordinate = (sf::Mouse::getPosition(window).y / 128) * 128.f;
					selectionIndicator.setPosition({1024.f, yCoordinate});
				}
				else renderSelectionIndicator = false;
				if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LAlt) && sf::Keyboard::isKeyPressed(sf::Keyboard::Key::G) && sf::Keyboard::isKeyPressed(sf::Keyboard::Key::M) && sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) && !isPaused) {
					currency += 100;
				}
				//enemy.update(deltaTime, tiles.data(), 16, 16);
				if (!isPaused) {
					if (waveIsActive) {
						waves[activeWaveIndex].update(enemies, deltaTime);
						if (waves[activeWaveIndex].checkStatus(enemies)) {
							activeWaveIndex++;
							waveIsActive = false;
							if (activeWaveIndex >= waves.size()) {
								waveIsActive = false;
								gameState = gameState::endScreen;
								endScreenText.setString("You Win!");
								endScreenText.setOrigin(endScreenText.getLocalBounds().size / 2.0f);
								endScreenText.setPosition({ window.getSize().x / 2.0f, window.getSize().y / 2.0f });
								isInGame.store(false);
							}
						}
						if (lives <= 0) {
							waveIsActive = false;
							gameState = gameState::endScreen;
							endScreenText.setString("Game Over");
							endScreenText.setOrigin(endScreenText.getLocalBounds().size / 2.0f);
							endScreenText.setPosition({ window.getSize().x / 2.0f, window.getSize().y / 2.0f });
							isInGame.store(false);
						}
					}
					if (tower.isActive()) {
						tower.setPosition(window.mapPixelToCoords({ sf::Mouse::getPosition(window) }));
						rangeIndicator.setPosition(tower.getPosition());
					}
					for (Enemy& enemy : enemies) {
						enemy.update(deltaTime, tiles.data(), 16, 16, lives);
					}
					for (Tower& towerI : towers) {
						if (waveIsActive)
							towerI.updateCooldown(deltaTime);
						towerI.updateFlashCooldown(deltaTime);
						for (const Enemy& enemy : enemies) {
							if (enemy.getIsDead()) continue; // Skip dead enemies
							sf::Vector2f direction = enemy.getPosition() - towerI.getPosition();
							float distance = direction.lengthSquared();

							if (distance <= towerI.getRange() * towerI.getRange() && towerI.getType() == type::turret) {
								towerI.shoot(enemy.getPosition(), turretProjectiles, tileSet);
								break;
							}
							if (distance <= towerI.getRange() * towerI.getRange() && towerI.getType() == type::rocket) {
								towerI.shoot(enemy.getPosition(), rocketProjectiles, tileSet);
								break;
							}
							if (distance <= towerI.getRange() * towerI.getRange() && towerI.getType() == type::railgun) {
								towerI.shoot(enemy.getPosition(), railgunProjectiles, tileSet);
								break;
							}
						}
					}
				}
				window.clear(sf::Color::Black);
				window.draw(tileMap);
				window.draw(secondaryTileMap);
				window.draw(sideBar);
				window.draw(sideTowers);
				window.draw(startWave);
				window.draw(startWaveText);
				window.draw(pauseButton);
				window.draw(pauseText);
				window.draw(turretText);
				window.draw(rocketText);
				window.draw(railText);
				if (renderSelectionIndicator) window.draw(selectionIndicator);
				for (const Enemy& enemy : enemies) {
					if (enemy.getType() == EnemyType::normal || enemy.getType() == EnemyType::tank) continue;
					window.draw(enemy);
				}
				for (const Enemy& enemy : enemies) {
					if (enemy.getType() == EnemyType::armored || enemy.getType() == EnemyType::heavyArmored || enemy.getIsDead()) continue;
					window.draw(enemy.getSecondary());
				}
				for (const Enemy& enemy : enemies) {
					if (enemy.getType() == EnemyType::armored || enemy.getType() == EnemyType::heavyArmored) continue;
					window.draw(enemy);
				}
				//window.draw(enemy);
				for (int i = 0; i < towers.size(); i++) {
					window.draw(towers[i]);
				}
				for (Explosion& explosion : deathExplosions) {
					if (explosion.isActive()) {
						//when adding pause menu make the update cooldown conditional on if its not paused
						if (!isPaused)
							explosion.updateCooldown(deltaTime);
						window.draw(explosion);
					}
				}
				for (Explosion& explosion : explosions) {
					if (explosion.isActive()) {
						//when adding pause menu make the update cooldown conditional on if its not paused
						if (!isPaused)
							explosion.updateCooldown(deltaTime);
						window.draw(explosion);
					}
				}
				for (Projectile& projectile : turretProjectiles) {
					if (projectile.isActive()) {
						//if paused make this entire logic conditional except the draw
						if (!isPaused) {
							CollisionResult result = projectile.update(deltaTime, enemies, currency, explosions, deathExplosions, explosionTexture);
							if (result == CollisionResult::OutOfRange) {
								projectile.setActive(false);
							}
						}
						window.draw(projectile);
					}
				}
				for (Projectile& projectile : rocketProjectiles) {
					if (projectile.isActive()) {
						//if paused make this entire logic conditional except the draw
						if (!isPaused) {
							CollisionResult result = projectile.update(deltaTime, enemies, currency, explosions, deathExplosions, explosionTexture);
							if (result == CollisionResult::OutOfRange) {
								projectile.setActive(false);
							}
						}
						window.draw(projectile);
					}
				}
				for (Projectile& projectile : railgunProjectiles) {
					if (projectile.isActive()) {
						//if paused make this entire logic conditional except the draw
						if (!isPaused) {
							CollisionResult result = projectile.update(deltaTime, enemies, currency, explosions, deathExplosions, explosionTexture);
							if (result == CollisionResult::OutOfRange) {
								projectile.setActive(false);
							}
						}
						window.draw(projectile);
					}
				}
				if (towerSelected && !tower.isActive()) {
					window.draw(unselect);
					window.draw(unselectText);
					window.draw(rangeIndicator);
				}
				if (tower.isActive()) {
					if (!tower.place(tower.getPosition(), tiles.data(), spawnTile, towers, currency))
						tower.setRed(0.5);
					else tower.setRed(1);
					window.draw(rangeIndicator);
					window.draw(unselect);
					window.draw(unselectText);
					window.draw(tower);
				}
				currencyText.setString("Currency: " + std::to_string(currency));
				window.draw(currencyText);
				waveText.setString("Wave: " + std::to_string(activeWaveIndex + 1) + "/" + std::to_string(waves.size()));
				window.draw(waveText);
				livesText.setString("Lives: " + std::to_string(lives));
				livesText.setOrigin({ livesText.getLocalBounds().size.x, 0 });
				window.draw(livesText);
				if (isPaused) {
					window.draw(darkener);
					window.draw(resumeButton);
					window.draw(resumeText);
				}
		}
		window.display();
	}
	return 0;
}