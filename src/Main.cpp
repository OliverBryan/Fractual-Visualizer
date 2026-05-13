#include <SFML/Graphics.hpp>

#include <iostream>
#include <complex>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <execution>

// max size: 32768
constexpr unsigned short TPS = 60;
constexpr unsigned int WIDTH = 12800;
constexpr unsigned int HEIGHT = 12800;
constexpr int BAILOUT = 1000;

enum class InterpolationType {
	RootLerp,
	RootLerpFixedScale,
	Logarithmic,
	LogarithmicFixedScale,
	Cyclic
};

double mandelbrot(std::complex<double> c, int maxIterations) {
	std::complex<double> z = c;

	for (int i = 0; i < maxIterations; i++) {
		if (z.real() * z.real() + z.imag() * z.imag() >= static_cast<double>(BAILOUT * BAILOUT))
			return static_cast<double>(i) + 1.0 - (std::log(std::log(std::abs(z))) / std::log(2.0));

		z = (z * z) + c;
	}

	return -1.0;
}

double computeInterpolatedColor(double escapeValue, double maxIterations, InterpolationType interpolationType) {
	switch (interpolationType) {
	case InterpolationType::RootLerp:
		return 205.0 * std::pow(escapeValue / maxIterations, 0.2) + 50.0;
	case InterpolationType::RootLerpFixedScale:
		return 205.0 * std::min(1.0, std::pow(escapeValue / 500.0, 0.2)) + 50.0;
	case InterpolationType::Logarithmic:
		return 255.0 * (std::log(1 + escapeValue) / std::log(1 + maxIterations));
	case InterpolationType::LogarithmicFixedScale:
		return 255.0 * (std::log(1 + escapeValue) / std::log(500));
	case InterpolationType::Cyclic:
		return 255.0 * (0.5 + (0.5 * std::cos(3.1415 + (3 * std::log(escapeValue)))));
	default:
		return 255.0;
	}
}

void drawFractal(sf::Texture& texture, int maxIterations, InterpolationType interpolationType) {
	std::vector<std::uint8_t> pixels(WIDTH * HEIGHT * 4);

	std::vector<std::size_t> rows(HEIGHT);
	std::iota(rows.begin(), rows.end(), 0);

	std::for_each(std::execution::par, rows.begin(), rows.end(), [&](std::size_t y) {
		for (std::size_t x = 0; x < WIDTH; x++) {
			double real = (static_cast<double>(x) / (WIDTH / 4.0)) - 3.0;
			double imag = ((static_cast<double>(y) / (HEIGHT / 4.0)) - 2.0) * -1.0;

			double escapeValue = mandelbrot(std::complex<double>(real, imag), maxIterations);

			std::size_t i = ((y * WIDTH) + x) * 4;
			pixels[i] = 0;
			pixels[i + 1] = 0;
			pixels[i + 2] = (escapeValue == -1.0 ? 0 : static_cast<std::uint8_t>(computeInterpolatedColor(escapeValue, maxIterations, interpolationType)));
			pixels[i + 3] = 255;
		}
	});

	texture.update(pixels.data());
}

int main() {
	sf::Shader shader;
	if (!shader.loadFromFile("mandelbrot.frag", sf::Shader::Type::Fragment)) {
		std::cout << "Error: could not load fragment shader" << std::endl;
		return -1;
	}

	for (int maxIterations = 10; maxIterations <= 10000; maxIterations *= 10) {
		std::cout << "Computing fractal image for " << maxIterations << " iterations..." << std::endl;
		sf::Clock clock;

		sf::RectangleShape rs(sf::Vector2f(WIDTH, HEIGHT));

		shader.setUniform("u_resolution", sf::Vector2f(WIDTH, HEIGHT));
		shader.setUniform("u_maxIterations", maxIterations);
		shader.setUniform("u_bailout", BAILOUT);

		sf::RenderTexture renderTexture(sf::Vector2u(WIDTH, HEIGHT));
		renderTexture.clear(sf::Color::Black);
		renderTexture.draw(rs, &shader);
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