/*
* Filename csma_cd.c
* Author: Sahil Raj
* Date: Thursday 09 October 2025 04:52:01 PM IST
*/

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

void simul() {
	
	double tprop;
	double tframe;

	printf("Enter the propagation delay (ms): ");
	scanf("%lf", &tprop);
	printf("Enter the frame time (ms): ");
	scanf("%lf", &tframe);

	printf("Propagation Delay | Througput [tframe = %.4f]\n", tframe);
	double dt = 0.1 * tprop;
	for (int i = -9; i<10; i++) {
		double Tprop = tprop + i * dt;
		double a = Tprop / tframe;
		double tp = 1 / (1 + 2 * exp(1) * a);
		printf("[tprop: %.4f] - througput (%.6f)\n", Tprop, tp);
	}
}

int main() {
	double tprop;
	double tframe;

	printf("Enter the propagation delay (ms): ");
	scanf("%lf", &tprop);
	printf("Enterh the frame time (ms): ");
	scanf("%lf", &tframe);

	double a = tprop / tframe;
	double tp = 1 / (1 + 2 * exp(1) * a);
	printf("The throughput of the system is: %f\n", tp);


	// Determine the throughput variance of the system 
	// based on the propagation delay of the system
	simul();
	
	return 0;
}
