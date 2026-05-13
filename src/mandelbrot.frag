uniform vec2 u_resolution;
uniform int u_maxIterations;
uniform int u_bailout;

void main() {
	vec2 c = (gl_FragCoord.xy / u_resolution.xy) * 4.0 - vec2(3.0, 2.0);
	vec2 z = c;
	int i = 0;

	while (i < u_maxIterations) {
		if (dot(z, z) > float(u_bailout * u_bailout))
			break;
		
		z = vec2(z.x * z.x - z.y * z.y, 2.0 * z.x * z.y) + c;

		i++;
	}

	if (i == u_maxIterations) {
		gl_FragColor = vec4(0.0, 0.0, 0.0, 1.0);
	}
	else {
		float escapeValue = float(i) + 1.0 - (log(log(sqrt(dot(z, z)))) / log(2.0));
		float blueValue = log(1 + escapeValue) / log(500);
		
		gl_FragColor = vec4(0.0, 0.0, blueValue, 1.0);
	}
}