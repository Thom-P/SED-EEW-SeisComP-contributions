/***************************************************************************
 *   Copyright (C) by ETHZ/SED                                             *
 *                                                                         *
 * This program is free software: you can redistribute it and/or modify    *
 * it under the terms of the GNU Affero General Public License as published*
 * by the Free Software Foundation, either version 3 of the License, or    *
 * (at your option) any later version.                                     *
 *                                                                         *
 * This program is distributed in the hope that it will be useful,         *
 * but WITHOUT ANY WARRANTY; without even the implied warranty of          *
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the           *
 * GNU Affero General Public License for more details.                     *
 *                                                                         *
 * Authors of the Software: Michael Fischer and Yannik Behr                *
 ***************************************************************************/

#define SEISCOMP_COMPONENT VsMagnitude

#include <cmath>
#include <cctype>
#include <iostream>
#include <fstream>
#include <cstring>
#include <seiscomp/logging/log.h>
#include <seiscomp/math/math.h>
#include <seiscomp/math/geo.h>

#include "equations.h"

VsEquations::VsEquations() {
	norm = 1.0;
	u1_acc = 0.36f;
	u1_disp = -0.93f;
	a_P = -1.627f;
	b_P = 8.94f;
	a_S = -1.459f; // nb: matching PhD thesis p. 153 (previously -1.45) 
	b_S = 8.05f;
	sigma_P = 0.45f;
	sigma_S = 0.41f;
	u1_ZA = 0.44f; // nb: matching PhD thesis p. 356 (previously 0.43)
	u1_ZV = 0.55f;
	u1_HA = -0.46f;
	u1_HV = -0.55f;
	Z_av_bound = -0.01f;
	// Initialize working copy with default values
	memcpy(attenuation, defaultAttenuation, sizeof(attenuation));
}

VsEquations::~VsEquations() {
}

void VsEquations::logParameters() const {
	SEISCOMP_INFO("Current equation parameters:");
	SEISCOMP_INFO("  ground-motion ratio: u1_acc=%.9g u1_disp=%.9g",
	              u1_acc, u1_disp);
	SEISCOMP_INFO("  magnitude P: a_P=%.9g b_P=%.9g sigma_P=%.9g",
	              a_P, b_P, sigma_P);
	SEISCOMP_INFO("  magnitude S: a_S=%.9g b_S=%.9g sigma_S=%.9g",
	              a_S, b_S, sigma_S);
	SEISCOMP_INFO("  P/S classification: u1_ZA=%.9g u1_ZV=%.9g u1_HA=%.9g u1_HV=%.9g Z_av_bound=%.9g",
	              u1_ZA, u1_ZV, u1_HA, u1_HV, Z_av_bound);
}

const float VsEquations::defaultAttenuation[2][6][2][7] =
//   a       b       c1     c2     d     e       sigma
{{{{ 0.72, -3.3e-3 , 1.6 , 1.05, -1.2 , -1.06   , 0.31 }, //P,HA,rock
   { 0.74, -2.5e-3 , 2.41, 0.95, -1.26, -1.05   , 0.29 }}, //P,HA,soil
  {{ 0.80, -8.4e-4 , 0.76, 1.03, -1.24, -3.103  , 0.27 }, //P,HV,rock
   { 0.84, -5.4e-4 , 1.21, 0.97, -1.28, -3.13   , 0.26 }}, //P,HV,soil
  {{ 0.95, -1.7e-7 , 2.16, 1.08, -1.27, -4.96   , 0.28 }, //P,HD,rock
   { 0.94, -5.17e-7, 2.26, 1.02, -1.16, -5.01   , 0.3  }}, //P,HD,soil
  {{ 0.74, -4.01e-3, 1.75, 1.09, -1.2 , -0.96   , 0.29 }, //P,ZA,rock
   { 0.74, -5.17e-7, 2.03, 0.97, -1.2 , -0.77   , 0.31 }}, //P,ZA,soil
  {{ 0.82, -8.54e-4, 1.14, 1.10, -1.36, -2.901  , 0.26 }, //P,ZV,rock
   { 0.81, -2.65e-6, 1.4 , 1.0 , -1.48, -2.55   , 0.30 }}, //P,ZV,soil
  {{ 0.96, -1.98e-6, 1.66, 1.16, -1.34, -4.79   , 0.28 }, //P,ZD,rock
   { 0.93, -1.09e-7, 1.5 , 1.04, -1.23, -4.74   , 0.31 }}}, //P,ZD,soil
 {{{ 0.73, -7.2e-4 , 1.16, 0.96, -1.48, -0.42   , 0.31 }, //S,HA,rock
   { 0.71, -2.38e-3, 1.72, 0.96, -1.44, -2.45e-2, 0.33 }}, //S,HA,soil
  {{ 0.86, -5.58e-4, 0.84, 0.98, -1.37, -2.58   , 0.28 }, //S,HV,rock
   { 0.89, -8.4e-4 , 1.39, 0.95, -1.47, -2.24   , 0.32 }}, //S,HV,soil
  {{ 1.03, -1.01e-7, 1.09, 1.13, -1.43, -4.34   , 0.27 }, //S,HD,rock
   { 1.08, -1.2e-6 , 1.95, 1.09, -1.56, -4.1    , 0.32 }}, //S,HD,soil
  {{ 0.78, -2.7e-3 , 1.76, 1.11, -1.38, -0.75   , 0.30 }, //S,ZA,rock
   { 0.75, -2.47e-3, 1.59, 1.01, -1.47, -0.36   , 0.30 }}, //S,ZA,soil
  {{ 0.90, -1.03e-3, 1.39, 1.09, -1.51, -2.78   , 0.25 }, //S,ZV,rock
   { 0.88, -5.41e-4, 1.53, 1.04, -1.48, -2.54   , 0.27 }}, //S,ZV,soil
  {{ 1.04, -1.12e-5, 1.38, 1.18, -1.37, -4.74   , 0.25 }, //S,ZD,rock
   { 1.03, -4.92e-6, 1.55, 1.08, -1.36, -4.57   , 0.28 }}}}; //S,ZD,soil

bool VsEquations::loadCoefficients(const std::string& filename) {
	if (filename.empty()) {
		return false;
	}
	
	return loadFromTxt(filename);
}

bool VsEquations::loadFromTxt(const std::string& filename) {
	FILE* file = fopen(filename.c_str(), "r");
	if (!file) {
		std::cerr << "Failed to open coefficient file: " << filename << std::endl;
		return false;
	}
	
	// Load 168 attenuation coefficients followed by u1_acc, u1_disp, a_P, b_P, a_S, b_S
	// Lines starting with # are skipped (comments)
	const int attenuationCount = 168;
	const int totalCount = attenuationCount + 13;
	float* ptr = (float*)attenuation;
	int count = 0;
	int ch;
	
	while (count < totalCount && (ch = fgetc(file)) != EOF) {
		if (std::isspace(static_cast<unsigned char>(ch)))
			continue;
		// Skip comment lines
		if (ch == '#') {
			while ((ch = fgetc(file)) != EOF && ch != '\n');
			continue;
		}
		
		// Put character back and read float
		ungetc(ch, file);
		float value;
		if (fscanf(file, "%f", &value) == 1) {
			if (count < attenuationCount)
				*(ptr + count) = value;
			else {
				switch (count - attenuationCount) {
					case 0: u1_acc = value; break;
					case 1: u1_disp = value; break;
					case 2: a_P = value; break;
					case 3: b_P = value; break;
					case 4: a_S = value; break;
					case 5: b_S = value; break;
					case 6: sigma_P = value; break;
					case 7: sigma_S = value; break;
					case 8: u1_ZA = value; break;
					case 9: u1_ZV = value; break;
					case 10: u1_HA = value; break;
					case 11: u1_HV = value; break;
					case 12: Z_av_bound = value; break;
					default:
						std::cerr << "Unexpected coefficient at position " << count + 1 << std::endl;
						fclose(file);
						return false;
				}
			}
			count++;
		} else {
			std::cerr << "Invalid coefficient at position " << count + 1
			          << " in file: " << filename << std::endl;
			fclose(file);
			return false;
		}
	}
	
	fclose(file);
	
	if (count != totalCount) {
		std::cerr << "Invalid coefficient file: expected " << totalCount
		          << " values, got " << count << std::endl;
		return false;
	}

	if (a_P == 0 || a_S == 0) {
		std::cerr << "Invalid coefficient file: a_P and a_S must be nonzero" << std::endl;
		return false;
	}
	if (!(sigma_P > 0) || !(sigma_S > 0)) {
		std::cerr << "Invalid coefficient file: sigma_P and sigma_S must be positive" << std::endl;
		return false;
	}
	
	std::cout << "Successfully loaded custom attenuation coefficients from " 
			  << filename << std::endl;
	return true;
}

const float VsEquations::geta(int PSclass, int WaveType, int SoilClass) {
	return attenuation[PSclass][WaveType][SoilClass][0];
}

const float VsEquations::getb(int PSclass, int WaveType, int SoilClass) {
	return attenuation[PSclass][WaveType][SoilClass][1];
}

const float VsEquations::getc1(int PSclass, int WaveType, int SoilClass) {
	return attenuation[PSclass][WaveType][SoilClass][2];
}

const float VsEquations::getc2(int PSclass, int WaveType, int SoilClass) {
	return attenuation[PSclass][WaveType][SoilClass][3];
}

const float VsEquations::getd(int PSclass, int WaveType, int SoilClass) {
	return attenuation[PSclass][WaveType][SoilClass][4];
}

const float VsEquations::gete(int PSclass, int WaveType, int SoilClass) {
	return attenuation[PSclass][WaveType][SoilClass][5];
}

const float VsEquations::getsigma(int PSclass, int WaveType, int SoilClass) {
	return attenuation[PSclass][WaveType][SoilClass][6];
}

float VsEquations::ground_motion_ratio(float ZA, float ZD) {
	return u1_acc * log10(ZA) + u1_disp * log10(ZD);
}

int VsEquations::psclass(float ZA, float ZV, float HA, float HV) {
	// return 0 for P-wave and 1 for S-wave
	float ps = u1_ZA * log10(ZA) + u1_ZV * log10(ZV) + u1_HA * log10(HA)
			+ u1_HV * log10(HV);
	return ps > Z_av_bound ? 0 : 1;
}

float VsEquations::mest(float ZAD, const int PSclass) {
	return PSclass == 1 ? a_S * ZAD + b_S : a_P * ZAD + b_P;
}

/* Commented out because never called in the code
float VsEquations::mesterr(const int PSclass) {
	return PSclass == 1 ? 0.41 : 0.45;
}
*/

float VsEquations::zavg(const int PSclass) {
	return PSclass == 1 ? 1./a_S * mag - b_S/a_S : 1./a_P * mag - b_P/a_P;
}

float VsEquations::zavgerr(const int PSclass) {
	//return PSclass == 1 ? 0.25 : 0.276; // 0.25 was probably miscalculated as sigma_S / a_P
	return PSclass == 1 ? sigma_S / std::fabs(a_S) : sigma_P / std::fabs(a_P);
}

float VsEquations::saturation(const float c1, const float c2) {
	float f1 = c1 * (atan(mag - 5) + 1.4);
	float f2 = exp(c2 * (mag - 5));
	return f1 * f2;
}

float VsEquations::edist(const float stlat, const float stlon) {
	// compute epicentral distance in km
	double distdg, azi1, azi2;
	Seiscomp::Math::Geo::delazi(eqlat, eqlon, stlat, stlon, &distdg, &azi1,
			&azi2);
	return (float) Seiscomp::Math::Geo::deg2km(distdg);
}

float VsEquations::edistalt(const float stlat, const float stlon) {
	// assume a constant depth of 3 km
	return sqrt(pow(VsEquations::edist(stlat, stlon), 2) + 9);
}

float VsEquations::amplitude(const float a, const float b, const float c1,
		const float c2, const float d, const float e, const float stlat,
		const float stlon) {
	// Envelope attenuation relationship
	float f0 = VsEquations::edistalt(stlat, stlon)
			+ VsEquations::saturation(c1, c2);
	float f1 = a * mag;
	float f2 = b * f0;
	float f3 = d * log10(f0);
	float f4 = e;
	// I think according to the specifications the following should be:
	// f1 - f2 - f3 + f4
	// It looks like the right sign is handled by changing the sign of b
	// and d in the corresponding table
	return f1 + f2 + f3 + f4;
}

enum {
	ha, hv, hd, za, zv, zd
};

float VsEquations::likelihood(float ZA, float ZV, float ZD, float HA, float HV,
		float HD, int PSclass, int Soilclass, float stlat, float stlon) {
	float a, b, c1, c2, d, e, sigma, sigma_zad, f3;
	float envelopes[4] = { ZV, HA, HV, HD };
	int wavetypes[4] = { zv, ha, hv, hd };
	sigma_zad = VsEquations::zavgerr(PSclass);
	float f1 = pow(
			VsEquations::ground_motion_ratio(ZA, ZD)
					- VsEquations::zavg(PSclass), 2)
			/ (2 * pow(sigma_zad, 2));
	norm *= 1.0/(sqrt(2*M_PI)*sigma_zad);

	float f2 = 0;
	for ( int kk = 0; kk < 4; kk++ ) {
		a = VsEquations::geta(PSclass, wavetypes[kk], Soilclass);
		b = VsEquations::getb(PSclass, wavetypes[kk], Soilclass);
		c1 = VsEquations::getc1(PSclass, wavetypes[kk], Soilclass);
		c2 = VsEquations::getc2(PSclass, wavetypes[kk], Soilclass);
		d = VsEquations::getd(PSclass, wavetypes[kk], Soilclass);
		e = VsEquations::gete(PSclass, wavetypes[kk], Soilclass);
		sigma = VsEquations::getsigma(PSclass, wavetypes[kk], Soilclass);
		norm *= 1.0/(sqrt(2*M_PI)*sigma);
		f3 = pow((log10(envelopes[kk]) -
				VsEquations::amplitude(a, b, c1, c2, d, e, stlat,stlon)), 2) /
				(2 * pow(sigma, 2));
		f2 += f3;
	}
	return f1 + f2;
}

void VsEquations::setmag(float magnitude) {
	mag = magnitude;
}

const float VsEquations::getmag() {
	return mag;
}

void VsEquations::setnorm(float norminit) {
	norm = norminit;
}

const float VsEquations::getnorm() {
	return norm;
}

void VsEquations::seteqlat(float eventlat) {
	eqlat = eventlat;
}

const float VsEquations::geteqlat() {
	return eqlat;
}

void VsEquations::seteqlon(float eventlon) {
	eqlon = eventlon;
}

const float VsEquations::geteqlon() {
	return eqlon;
}
