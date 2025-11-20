/*
* Filename csma_ca.c
* Author: Sahil Raj
* Date: Thursday 09 October 2025 05:18:17 PM IST
*/

#include <stdio.h>
#include <stdlib.h>

int main() {
	double L;
	double H;
	double C;
	double T;

	printf("Enter the length of the dataframe: ");
	scanf("%lf", &L);
	printf("Enter the overhead of ACK, CTS, RTS: ");
	scanf("%lf", &H);
	printf("Enter the capacity of the channel: ");
	scanf("%lf", &C);
	printf("Enter the slot time for contention window: ");
	scanf("%lf", &T);

	int cwsizes[4] = {4, 8, 16, 32};
	for (int i = 0; i < sizeof(cwsizes) / sizeof(int); i++) {
		int CW = cwsizes[i];
		double througput = (L + H) / (CW * C * T);
		printf("size: [%d] - %f\n", CW, througput);
	}

	return 0;
}
