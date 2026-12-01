// generated from file 'src/understudy.dsp' by dsp2cc:
// Code generated with Faust 2.85.9 (https://faust.grame.fr)


namespace understudy {

class Dsp: public PluginLV2 {
private:
	uint32_t fSampleRate;
	double fConst0;
	double fConst1;
	double fConst2;
	double fConst3;
	FAUSTFLOAT fHslider0;
	FAUSTFLOAT	*fHslider0_;
	double fRec1[2];
	FAUSTFLOAT fHslider1;
	FAUSTFLOAT	*fHslider1_;
	double fRec2[2];
	FAUSTFLOAT fHslider2;
	FAUSTFLOAT	*fHslider2_;
	double fRec3[2];
	double fConst4;
	double fConst5;
	double fVec0[2];
	double fConst6;
	double fConst7;
	double fConst8;
	double fRec14[2];
	double fConst9;
	double fConst10;
	double fConst11;
	double fConst12;
	double fConst13;
	double fRec15[2];
	double fVec1[2];
	double fConst14;
	double fRec13[2];
	double fConst15;
	double fConst16;
	double fConst17;
	double fRec12[2];
	double fRec11[2];
	double fRec6[2];
	double fRec7[2];
	double fRec8[2];
	double fRec9[2];
	double fRec10[2];
	double fConst18;
	double fConst19;
	double fConst20;
	double fRec5[2];
	double fRec17[2];
	double fConst21;
	double fConst22;
	double fConst23;
	double fConst24;
	double fConst25;
	double fRec18[3];
	double fVec2[2];
	double fConst26;
	double fConst27;
	double fConst28;
	double fRec16[2];
	double fVec3[2];
	double fConst29;
	double fConst30;
	double fConst31;
	double fRec4[2];
	double fVec4[2];
	double fConst32;
	double fConst33;
	double fRec0[2];

	void connect(uint32_t port,void* data);
	void clear_state_f();
	void init(uint32_t sample_rate);
	void compute(int count, FAUSTFLOAT *input0, FAUSTFLOAT *output0);

	static void clear_state_f_static(PluginLV2*);
	static void init_static(uint32_t sample_rate, PluginLV2*);
	static void compute_static(int count, FAUSTFLOAT *input0, FAUSTFLOAT *output0, PluginLV2*);
	static void del_instance(PluginLV2 *p);
	static void connect_static(uint32_t port,void* data, PluginLV2 *p);
public:
	Dsp();
	~Dsp();
};



Dsp::Dsp()
	: PluginLV2() {
	version = PLUGINLV2_VERSION;
	id = "understudy";
	name = N_("Understudy");
	mono_audio = compute_static;
	stereo_audio = 0;
	set_samplerate = init_static;
	activate_plugin = 0;
	connect_ports = connect_static;
	clear_state = clear_state_f_static;
	delete_instance = del_instance;
}

Dsp::~Dsp() {
}

inline void Dsp::clear_state_f()
{
	for (int l0 = 0; l0 < 2; l0 = l0 + 1) fRec1[l0] = 0.0;
	for (int l1 = 0; l1 < 2; l1 = l1 + 1) fRec2[l1] = 0.0;
	for (int l2 = 0; l2 < 2; l2 = l2 + 1) fRec3[l2] = 0.0;
	for (int l3 = 0; l3 < 2; l3 = l3 + 1) fVec0[l3] = 0.0;
	for (int l4 = 0; l4 < 2; l4 = l4 + 1) fRec14[l4] = 0.0;
	for (int l5 = 0; l5 < 2; l5 = l5 + 1) fRec15[l5] = 0.0;
	for (int l6 = 0; l6 < 2; l6 = l6 + 1) fVec1[l6] = 0.0;
	for (int l7 = 0; l7 < 2; l7 = l7 + 1) fRec13[l7] = 0.0;
	for (int l8 = 0; l8 < 2; l8 = l8 + 1) fRec12[l8] = 0.0;
	for (int l9 = 0; l9 < 2; l9 = l9 + 1) fRec11[l9] = 0.0;
	for (int l10 = 0; l10 < 2; l10 = l10 + 1) fRec6[l10] = 0.0;
	for (int l11 = 0; l11 < 2; l11 = l11 + 1) fRec7[l11] = 0.0;
	for (int l12 = 0; l12 < 2; l12 = l12 + 1) fRec8[l12] = 0.0;
	for (int l13 = 0; l13 < 2; l13 = l13 + 1) fRec9[l13] = 0.0;
	for (int l14 = 0; l14 < 2; l14 = l14 + 1) fRec10[l14] = 0.0;
	for (int l15 = 0; l15 < 2; l15 = l15 + 1) fRec5[l15] = 0.0;
	for (int l16 = 0; l16 < 2; l16 = l16 + 1) fRec17[l16] = 0.0;
	for (int l17 = 0; l17 < 3; l17 = l17 + 1) fRec18[l17] = 0.0;
	for (int l18 = 0; l18 < 2; l18 = l18 + 1) fVec2[l18] = 0.0;
	for (int l19 = 0; l19 < 2; l19 = l19 + 1) fRec16[l19] = 0.0;
	for (int l20 = 0; l20 < 2; l20 = l20 + 1) fVec3[l20] = 0.0;
	for (int l21 = 0; l21 < 2; l21 = l21 + 1) fRec4[l21] = 0.0;
	for (int l22 = 0; l22 < 2; l22 = l22 + 1) fVec4[l22] = 0.0;
	for (int l23 = 0; l23 < 2; l23 = l23 + 1) fRec0[l23] = 0.0;
}

void Dsp::clear_state_f_static(PluginLV2 *p)
{
	static_cast<Dsp*>(p)->clear_state_f();
}

inline void Dsp::init(uint32_t sample_rate)
{
	fSampleRate = sample_rate;
	fConst0 = std::min<double>(1.92e+05, std::max<double>(1.0, static_cast<double>(fSampleRate)));
	fConst1 = std::tan(282.7433388230814 / fConst0);
	fConst2 = 1.0 / fConst1;
	fConst3 = 1.0 - fConst2;
	fConst4 = 1.0 / std::tan(2271.3714885454206 / fConst0);
	fConst5 = 1.0 - fConst4;
	fConst6 = 1.0 / std::tan(22.61946710584651 / fConst0);
	fConst7 = 1.0 - fConst6;
	fConst8 = 1.0 / (fConst6 + 1.0);
	fConst9 = std::tan(18.53539665617978 / fConst0);
	fConst10 = 1.0 / fConst9;
	fConst11 = 1.0 - fConst10;
	fConst12 = 0.95 / fConst9;
	fConst13 = 1.0 / (fConst10 + 1.0);
	fConst14 = 1.0 / (fConst4 + 1.0);
	fConst15 = 1.0 / std::tan(2252.5219326238816 / fConst0);
	fConst16 = 1.0 - fConst15;
	fConst17 = 1.0 / (fConst15 + 1.0);
	fConst18 = 1.0 / std::tan(47123.8898038469 / fConst0);
	fConst19 = 1.0 - fConst18;
	fConst20 = 1.0 / (fConst18 + 1.0);
	fConst21 = std::tan(37699.11184307752 / fConst0);
	fConst22 = 2.0 * (1.0 - 1.0 / mydsp_faustpower2_f(fConst21));
	fConst23 = 1.0 / fConst21;
	fConst24 = (fConst23 + -1.414213562373095) / fConst21 + 1.0;
	fConst25 = 1.0 / ((fConst23 + 1.414213562373095) / fConst21 + 1.0);
	fConst26 = 1.0 / std::tan(1033.583983031042 / fConst0);
	fConst27 = 1.0 - fConst26;
	fConst28 = 1.0 / (fConst26 + 1.0);
	fConst29 = 1.0 / std::tan(483.80526865282815 / fConst0);
	fConst30 = 1.0 - fConst29;
	fConst31 = 1.0 / (fConst29 + 1.0);
	fConst32 = 4.24 / fConst1;
	fConst33 = 1.0 / (fConst2 + 1.0);
	clear_state_f();
}

void Dsp::init_static(uint32_t sample_rate, PluginLV2 *p)
{
	static_cast<Dsp*>(p)->init(sample_rate);
}

void always_inline Dsp::compute(int count, FAUSTFLOAT *input0, FAUSTFLOAT *output0)
{
#define fHslider0 (*fHslider0_)
#define fHslider1 (*fHslider1_)
#define fHslider2 (*fHslider2_)
	double fSlow0 = 0.0010000000000000009 * static_cast<double>(fHslider0);
	double fSlow1 = 0.0010000000000000009 * static_cast<double>(fHslider1);
	double fSlow2 = 0.0010000000000000009 * static_cast<double>(fHslider2);
	for (int i0 = 0; i0 < count; i0 = i0 + 1) {
		fRec1[0] = fSlow0 + 0.999 * fRec1[1];
		double fTemp0 = 1e+04 * fRec1[0] * (1.0 - 0.1 * fRec1[0]) + 1e+05;
		fRec2[0] = fSlow1 + 0.999 * fRec2[1];
		double fTemp1 = 1e+04 * fRec2[0] * (1.0 - 0.1 * fRec2[0]) + 1e+05;
		fRec3[0] = fSlow2 + 0.999 * fRec3[1];
		double fTemp2 = 1e+04 * fRec3[0] * (1.0 - 0.1 * fRec3[0]) + 1e+05;
		double fTemp3 = static_cast<double>(input0[i0]);
		fVec0[0] = fTemp3;
		fRec14[0] = -(fConst8 * (fConst7 * fRec14[1] - fConst6 * (fTemp3 - fVec0[1])));
		fRec15[0] = fConst13 * (fConst12 * (fRec14[0] - fRec14[1]) - fConst11 * fRec15[1]);
		double fTemp4 = tanh(0.2857142857142857 * (3.7 * fRec15[0] + 0.95 * fRec14[0]));
		fVec1[0] = fTemp4;
		fRec13[0] = fConst14 * (3.5 * (fTemp4 + fVec1[1]) - fConst5 * fRec13[1]);
		fRec12[0] = -(fConst17 * (fConst16 * fRec12[1] - (fRec13[0] + fRec13[1])));
		double fTemp5 = 0.67 * fRec12[0];
		fRec11[0] = std::max<double>(std::fabs(fTemp5), 0.99979 * fRec11[1]);
		double fTemp6 = std::max<double>(0.05 * fRec11[0], 0.0001);
		double fTemp7 = ((fTemp5 > fTemp6) ? 1.0 : ((fTemp5 < -fTemp6) ? fRec6[1] : 0.0));
		fRec6[0] = fTemp7;
		double fTemp8 = fTemp7 * (1.0 - fRec6[1]);
		double fTemp9 = ((fTemp8 > 0.5) ? 1.0 - fRec7[1] : fRec7[1]);
		fRec7[0] = fTemp9;
		double fTemp10 = (((fTemp8 * fRec7[1]) > 0.5) ? 1.0 - fRec8[1] : fRec8[1]);
		fRec8[0] = fTemp10;
		fRec9[0] = ((fTemp9 > 0.5) ? 1.0 : 0.0);
		fRec10[0] = ((fTemp10 > 0.5) ? 1.0 : 0.0);
		fRec5[0] = -(fConst20 * (fConst19 * fRec5[1] - (fRec10[0] + fRec10[1])));
		fRec17[0] = -(fConst20 * (fConst19 * fRec17[1] - (fRec9[0] + fRec9[1])));
		fRec18[0] = 3.5 * fTemp4 - fConst25 * (fConst24 * fRec18[2] + fConst22 * fRec18[1]);
		double fTemp11 = (fRec18[2] + fRec18[0] + 2.0 * fRec18[1]) * (0.497 - 1.0715 * fRec17[0]);
		fVec2[0] = fTemp11;
		fRec16[0] = -(fConst28 * (fConst27 * fRec16[1] - fConst25 * (fTemp11 + fVec2[1])));
		double fTemp12 = fRec16[0] * (0.497 - 1.0715 * fRec5[0]);
		fVec3[0] = fTemp12;
		fRec4[0] = -(fConst31 * (fConst30 * fRec4[1] - (fTemp12 + fVec3[1])));
		double fTemp13 = (0.095 * (fRec14[0] * fRec2[0] / fTemp1) + 0.068 * (fRec16[0] * fRec1[0] / fTemp0) + 0.23700000000000002 * (fRec4[0] * fRec3[0] / fTemp2)) / (1.0 / fTemp2 + 1.0 / fTemp1 + 1.0 / fTemp0 + 1e-06);
		fVec4[0] = fTemp13;
		fRec0[0] = fConst33 * (fConst32 * (fTemp13 - fVec4[1]) - fConst3 * fRec0[1]);
		output0[i0] = static_cast<FAUSTFLOAT>(3.4 * tanh(0.2882352941176471 * fRec0[0]));
		fRec1[1] = fRec1[0];
		fRec2[1] = fRec2[0];
		fRec3[1] = fRec3[0];
		fVec0[1] = fVec0[0];
		fRec14[1] = fRec14[0];
		fRec15[1] = fRec15[0];
		fVec1[1] = fVec1[0];
		fRec13[1] = fRec13[0];
		fRec12[1] = fRec12[0];
		fRec11[1] = fRec11[0];
		fRec6[1] = fRec6[0];
		fRec7[1] = fRec7[0];
		fRec8[1] = fRec8[0];
		fRec9[1] = fRec9[0];
		fRec10[1] = fRec10[0];
		fRec5[1] = fRec5[0];
		fRec17[1] = fRec17[0];
		fRec18[2] = fRec18[1];
		fRec18[1] = fRec18[0];
		fVec2[1] = fVec2[0];
		fRec16[1] = fRec16[0];
		fVec3[1] = fVec3[0];
		fRec4[1] = fRec4[0];
		fVec4[1] = fVec4[0];
		fRec0[1] = fRec0[0];
	}
#undef fHslider0
#undef fHslider1
#undef fHslider2
}

void __rt_func Dsp::compute_static(int count, FAUSTFLOAT *input0, FAUSTFLOAT *output0, PluginLV2 *p)
{
	static_cast<Dsp*>(p)->compute(count, input0, output0);
}


void Dsp::connect(uint32_t port,void* data)
{
	switch ((PortIndex)port)
	{
	case DIRECT: 
		fHslider1_ = (float*)data; // , 7.0, 0.0, 1e+01, 0.01 
		break;
	case OCT1: 
		fHslider0_ = (float*)data; // , 6.0, 0.0, 1e+01, 0.01 
		break;
	case OCT2: 
		fHslider2_ = (float*)data; // , 0.0, 0.0, 1e+01, 0.01 
		break;
	default:
		break;
	}
}

void Dsp::connect_static(uint32_t port,void* data, PluginLV2 *p)
{
	static_cast<Dsp*>(p)->connect(port, data);
}


PluginLV2 *plugin() {
	return new Dsp();
}

void Dsp::del_instance(PluginLV2 *p)
{
	delete static_cast<Dsp*>(p);
}

/*
typedef enum
{
   DIRECT, 
   OCT1, 
   OCT2, 
} PortIndex;
*/

} // end namespace understudy
