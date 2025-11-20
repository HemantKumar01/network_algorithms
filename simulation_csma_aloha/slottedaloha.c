
/*
* Filename slottedaloha.c
* Author: Sahil Raj
* Date: Thursday 09 October 2025 03:24:04 PM IST
*/

// Pure ALOHA simulation

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

int main() {

	int nS; // Numbers of station
	double tFr; // The Frame Time
	double N; // Number of frames send in 1Tfr time

	printf("Slotted ALOHA throughput simulation.\n");

	printf("Enter the number of stations: ");
	scanf("%d", &nS);
	printf("Enter the Tfr (Frame Transmission Time) [ms]: ");
	scanf("%lf", &tFr);
	printf("Enter the number of frames sent in 1Tfr: ");
	scanf("%lf", &N);

	double G = nS * N;
	double tp = G * exp(-G); // comput the throughput
	printf("The throughput of the channel is %f\n", tp);

	return 0;
}
