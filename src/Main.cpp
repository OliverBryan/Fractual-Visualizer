#include <SFML/Graphics.hpp>

#include <iostream>
#include <complex>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <execution>

constexpr unsigned short TPS = 60;
constexpr unsigned int WIDTH = 6400;
constexpr unsigned int HEIGHT = 6400;

bool mandelbrot(std::complex<double> c, int maxIterations) {
	std::complex<double> z = c;

	for (int i = 0; i < maxIterations; i++) {
		if (std::abs(z) >= 2)
			return false;

		z = (z * z) + c;
	}

	return true;
}

void draw(sf::Texture& texture, int maxIterations) {
	std::vector<std::uint8_t> pixels(WIDTH * HEIGHT * 4);

	std::vector<std::size_t> rows(HEIGHT);
	std::iota(rows.begin(), rows.end(), 0);

	std::for_each(std::execution::par, rows.begin(), rows.end(), [&](std::size_t y) {
		for (std::size_t x = 0; x < WIDTH; x++) {
			double real = (static_cast<double>(x) / (WIDTH / 4.0)) - 3.0;
			double imag = ((static_cast<double>(y) / (HEIGHT / 4.0)) - 2.0) * -1.0;

			bool isInSet = mandelbrot(std::complex<double>(real, imag), maxIterations);

			std::size_t i = ((y * WIDTH) + x) * 4;
			pixels[i] = 0;
			pixels[i + 1] = 0;
			pixels[i + 2] = (isInSet ? 255 : 0);
			pixels[i + 3] = 255;
		}
	});

	texture.update(pixels.data());
}

int main() {
	for (int maxIterations = 10; maxIterations <= 10000; maxIterations *= 10) {
		std::cout << "Computing fractal image for " << maxIterations << " iterations..." << std::endl;
		sf::Clock clock;

		sf::Texture texture(sf::Vector2u(WIDTH, HEIGHT));
		sf::Sprite sprite(texture);

		draw(texture, maxIterations);

		sf::RenderTexture renderTexture(sf::Vector2u(WIDTH, HEIGHT));
		renderTexture.clear(sf::Color::Black);
		renderTexture.draw(sprite);
		renderTexture.display();

		sf::Image image = renderTexture.getTexture().copyToImage();
		if (!image.saveToFile(std::to_string(maxIterations) + " iterations.png"))
			std::cout << "Error: could not save image" << std::endl;

		sf::Time elapsedTime = clock.getElapsedTime();
		std::cout << elapsedTime.asSeconds() << " seconds total computation time" << std::endl;
	}

	std::cout << "Done" << std::endl;

	return 0;
}