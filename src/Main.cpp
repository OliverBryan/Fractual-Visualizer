#include <SFML/Graphics.hpp>

#include <iostream>
#include <complex>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <execution>
#include <thread>
#include <mutex>

constexpr unsigned short TPS = 60;
constexpr unsigned int WIDTH = 6400;
constexpr unsigned int HEIGHT = 6400;

int mandelbrot(std::complex<double> c, int maxIterations) {
	std::complex<double> z = c;

	for (int i = 0; i < maxIterations; i++) {
		if (std::abs(z) >= 2)
			return i;

		z = (z * z) + c;
	}

	return -1;
}

void draw(sf::Texture& texture, int maxIterations) {
	std::vector<std::uint8_t> pixels(WIDTH * HEIGHT * 4);

	std::vector<std::size_t> rows(HEIGHT);
	std::iota(rows.begin(), rows.end(), 0);

	std::unordered_map<int, int> mp {
		{10, 9}, { 100, 99 }, { 1000, 993 }, { 10000, 9693 }
	};

	int maxEscapeValue = mp[maxIterations];

	std::vector<int> escapeValues(WIDTH * HEIGHT);
	std::for_each(std::execution::par, rows.begin(), rows.end(), [&](std::size_t y) {
		for (std::size_t x = 0; x < WIDTH; x++) {
			double real = (static_cast<double>(x) / (WIDTH / 4.0)) - 3.0;
			double imag = ((static_cast<double>(y) / (HEIGHT / 4.0)) - 2.0) * -1.0;

			int escapeValue = mandelbrot(std::complex<double>(real, imag), maxIterations);
			escapeValues[y * WIDTH + x] = escapeValue;

			std::size_t i = ((y * WIDTH) + x) * 4;
			pixels[i] = 0;
			pixels[i + 1] = 0;
			pixels[i + 2] = (escapeValue == -1 ? 0 : 255);
			pixels[i + 3] = 255;
		}
	});

	std::vector<std::size_t> histogram(static_cast<std::size_t>(maxIterations), 0);
	int escapedPixels = 0;
	for (int escapeValue : escapeValues) {
		if (escapeValue >= 0) {
			histogram[escapeValue]++;
			escapedPixels++;
		}
	}

	for (std::size_t i = 2; i < pixels.size(); i += 4) {
		if (pixels[i] == 255) {
			double interpolationFactor = static_cast<double>(std::accumulate(histogram.begin(), histogram.begin() + escapeValues[i / 4] + 1, static_cast<std::size_t>(0))) / static_cast<double>(escapedPixels);

			pixels[i] = static_cast<std::uint8_t>(static_cast<double>(pixels[i]) * interpolationFactor);
		}
	}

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