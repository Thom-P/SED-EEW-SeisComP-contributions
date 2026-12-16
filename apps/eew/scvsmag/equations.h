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

#ifndef VSEQUATIONS_H_
#define VSEQUATIONS_H_

#include <string>

class VsEquations {
private:
	float mag, eqlat, eqlon, norm;
	// HA, HV, HD, ZA, ZV, ZD
	static const float defaultAttenuation[2][6][2][7];
	
	// Working copy of attenuation coefficients (can be replaced with custom values)
	float attenuation[2][6][2][7];
	float u1_acc, u1_disp, a_P, b_P, a_S, b_S, sigma_P, sigma_S, u1_ZA, u1_ZV, u1_HA, u1_HV, Z_av_bound;
	
	// Text file loading helper
	bool loadFromTxt(const std::string& filename);
	
public:
	VsEquations();
	virtual ~VsEquations();
	
	// Load coefficients from text file, replacing defaults
	// Returns true if successful, false otherwise
	bool loadCoefficients(const std::string& filename);
	void logParameters() const;
	
	const float geta(int PSclass, int WaveType, int SoilClass);
	const float getb(int PSclass, int WaveType, int SoilClass);
	const float getc1(int PSclass, int WaveType, int SoilClass);
	const float getc2(int PSclass, int WaveType, int SoilClass);
	const float getd(int PSclass, int WaveType, int SoilClass);
	const float gete(int PSclass, int WaveType, int SoilClass);
	const float getsigma(int PSclass, int WaveType, int SoilClass);
	float ground_motion_ratio(float ZA, float ZD);
	int psclass(float ZA, float ZV, float HA, float HV);
	float mest(float ZAD, const int PSclass);
	//float mesterr(const int PSclass);
	float zavg(const int PSclass);
	float zavgerr(const int PSclass);
	float saturation(const float c1, const float c2);
	float edist(const float stlat, const float stlon);
	float edistalt(const float stlat, const float stlon);
	float amplitude(const float a, const float b, const float c1,
			const float c2, const float d, const float e, const float stlat,
			const float stlon);
	float likelihood(float ZA, float ZV, float ZD, float HA, float HV, float HD,
			int PSclass, int Soilclass, float stlat, float stlon);
	// getters and setters
	const float geteqlat();
	void seteqlat(float eventlat);
	const float geteqlon();
	void seteqlon(float eventlon);
	const float getmag();
	void setmag(float magnitude);
	const float getnorm();
	void setnorm(float norminit);

};

#endif /* VSEQUATIONS_H_ */
