#include "SnakeWorld.h"

#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

void ASnakeWorld::DressKitchen(const FVector& C)
{
	// Share pigments on ordinary meshes: SnakeSurface assets do not support ISMs.
	enum { Teal, Jade, Indigo, Red, Mango, Gold, Ivory, Brass, Silver, Ink, Walnut, Mint, Spinach };
	const FLinearColor Paint[] = {
		{.012f,.14f,.15f}, {.045f,.36f,.31f}, {.03f,.045f,.16f}, {.58f,.035f,.048f},
		{1.f,.23f,.012f}, {1.f,.62f,.055f}, {.93f,.81f,.55f}, {.57f,.29f,.068f},
		{.39f,.43f,.47f}, {.009f,.012f,.025f}, {.16f,.055f,.022f}, {.35f,.95f,.63f}, {.09f,.21f,.025f}
	};
	enum { Box, Disc, Bead };
	UStaticMesh* Shapes[] = {
		LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")),
		LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")),
		LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))
	};
	UMaterialInterface* Pigments[UE_ARRAY_COUNT(Paint)] = {};
	bool bCutaway = false;
	auto Add = [&](int Shape, int Tint, FVector P, FVector Size, FRotator R = FRotator::ZeroRotator)
	{
		const bool Metal = Tint == Brass || Tint == Silver;
		if (!Pigments[Tint]) Pigments[Tint] = FixtureMaterial(Metal ? TEXT("M_Steel") : TEXT("M_Plaster"), Paint[Tint]);
		auto* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetupAttachment(Root);
		Part->SetStaticMesh(Shapes[Shape]);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCanEverAffectNavigation(false);
		Part->SetMaterial(0, Pigments[Tint]);
		Part->SetRelativeTransform(FTransform(R, C + P, Size / 100.));
		Part->RegisterComponent();
		Parts.Add(Part);
		if (bCutaway) OverviewOccluders.Add(Part);
	};

	// A block-print hanging opposite the sink. Hide with the cutaway's near wall.
	bCutaway = true;
	Add(Box, Walnut, {0,394,266}, {342,6,6});
	Add(Box, Red, {0,394,170}, {310,3,188});
	Add(Box, Indigo, {0,392,170}, {296,2,174});
	for (int I = -9; I <= 9; ++I)
	{
		for (int Z : {94,246}) Add(Box, Gold, {I*15.,390.,double(Z)}, {8,2,8}, {45,0,0});
		Add(Bead, I%2 ? Mango : Gold, {I*15.,394,71}, {5,5,12});
	}
	for (int X : {-94,0,94})
	{
		const double S = X ? .62 : 1.;
		for (int I = 0; I < 12; ++I)
		{
			const FRotator R(I*30.,0,0);
			Add(Bead, I%2 ? Mango : Gold, FVector(X,389,170)+R.Vector()*36*S, {54*S,4,16*S}, R);
			Add(Bead, Red, FVector(X,387,170)+R.Vector()*24*S, {30*S,4,9*S}, R);
		}
		Add(Bead, Ivory, {double(X),385,170}, {25*S,6,25*S});
		Add(Bead, Jade, {double(X),382,170}, {15*S,4,15*S});
	}
	bCutaway = false;
	for (int Side : {-1,1})
	{
		Add(Box, Teal, {399.*Side,0,49}, {2,798,98});
		Add(Box, Brass, {398.*Side,0,98}, {3,798,4});
		for (int I = -7; I <= 7; ++I)
			Add(Box, Jade, {397.*Side,50.*I,49}, {2,45,85});
	}

	// Rangoli on the open floor, well below the snake's belly.
	for (int I = 0; I < 16; ++I)
	{
		const FRotator R(0,I*22.5,0);
		Add(Disc, Ivory, R.Vector()*86, {7,7,.12});
		Add(Disc, I%2 ? Red : Mango, R.Vector()*50, {62,17,.14}, R);
		Add(Disc, Gold, R.Vector()*54, {33,6,.18}, R);
		Add(Disc, Jade, R.Vector()*26, {28,9,.22}, R);
	}
	Add(Disc, Ivory, {0,0,0}, {33,33,.26});
	Add(Disc, Red, {0,0,0}, {25,25,.30});
	Add(Disc, Gold, {0,0,0}, {12,12,.34});

	// Painted cupboard fronts, brass pulls, a tiled splashback and marigold toran.
	for (int I = -3; I < 3; ++I)
	{
		const double X = I*50.+25;
		Add(Box, Teal, {X,-377,235}, {49,5,127});
		Add(Box, Jade, {X,-374,235}, {41,2,117});
		Add(Box, Brass, {X+(I%2 ? -16 : 16),-371,191}, {2,4,16});
	}
	for (int I = -8; I <= 8; ++I)
	{
		Add(Box, Ivory, {20.*I,-398,131}, {19,3,76});
		Add(Box, Teal, {20.*I,-396,131}, {12,2,12}, {45,0,0});
	}
	for (int I = 0; I <= 72; ++I)
	{
		const double Z = 284 - 19*FMath::Abs(FMath::Sin(PI*I/18.));
		Add(Bead, I%6<3 ? Mango : Gold, {4.*I-144,-368,Z}, {6,6,7});
		if (I%3==0) Add(Bead, Teal, {4.*I-144,-368,Z-9}, {5,4,13}, {12,0,0});
	}
	for (int I : {-3,-2,-1,1,2,3})
	{
		const double X = I*44.-FMath::Sign(I)*22.;
		Add(Box, Teal, {X,-311,30}, {43,4,56});
		Add(Box, Brass, {X,-308,49}, {17,3,2});
	}
	// Kadai of palak paneer and an open seven-cup masala dabba.
	Add(Disc, Ink, {-100,-350,94}, {53,53,4});
	Add(Bead, Brass, {-100,-350,106}, {47,47,22});
	Add(Disc, Ink, {-100,-350,111}, {44,44,4});
	Add(Disc, Spinach, {-100,-350,113}, {41,41,1});
	for (int Side : {-1,1}) Add(Box, Ink, {-100.+Side*26,-350,110}, {14,4,4});
	Add(Disc, Silver, {100,-350,96}, {43,43,8});
	const int Spices[] = {Red, Mango, Gold, Walnut, Ivory, Teal, Brass};
	for (int I = 0; I < 7; ++I)
	{
		const FVector Offset = FRotator(0,60*I,0).Vector()*(I==6 ? 0. : 13.);
		Add(Disc, Silver, FVector(100,-350,101)+Offset, {13,13,5});
		Add(Disc, Spices[I], FVector(100,-350,104)+Offset, {11,11,1});
		Add(Box, Ivory, FVector(-100,-350,114)+Offset, {4,4,3}, {0,37.*I,0});
	}

	// East-wall puja counter. Only the counter itself blocks travel; keep the
	// figure, offerings and incense out of movement and floor-support queries.
	MakePart(Shapes[Box],C+FVector(370,-85,47),FRotator::ZeroRotator,
		FVector(.56,1.98,.94),Paint[Walnut],true,TEXT("M_Wood"));
	const FVector Shrine(370,-85,94);
	auto Ornament = [&](int Shape, int Tint, FVector P, FVector Size, FRotator R = FRotator::ZeroRotator)
	{
		Add(Shape,Tint,Shrine+P,Size,R);
	};
	// Ellipsoids running along a pair of landmarks overlap at each joint.
	auto Carve = [&](int Tint, FVector A, FVector B, double Width)
	{
		Ornament(Bead,Tint,(A+B)*.5,{(B-A).Size()+Width*.62,Width,Width},(B-A).Rotation());
	};
	Ornament(Box,Indigo,{26,0,60},{5,196,119});
	Ornament(Box,Brass,{23,0,118},{6,200,4});
	Ornament(Box,Red,{0,0,.4},{55,188,.8});
	Ornament(Box,Gold,{-26,0,1},{2,188,.45});
	for (double S : {-1.,1.})
	{
		Ornament(Box,Brass,{23,94*S,60},{5,3,119});
		Ornament(Box,Teal,{-28,48*S,-46},{2,88,78});
		Ornament(Box,Brass,{-30,12*S,-30},{3,3,21});
	}
	// A chased circular aureole, lotus plinth and seated, cross-legged figure.
	Ornament(Disc,Gold,{22,0,61},{99,99,2},{90,0,0});
	Ornament(Disc,Red,{20,0,61},{95,95,3},{90,0,0});
	Ornament(Disc,Brass,{18,0,62},{61,61,2},{90,0,0});
	for (int I=0; I<24; ++I)
	{
		const double A=I*PI/12.;
		Ornament(Bead,Gold,{17,44*FMath::Cos(A),61+44*FMath::Sin(A)},{3,3,3});
	}
	Ornament(Disc,Brass,{0,0,4},{74,47,6});
	Ornament(Disc,Gold,{0,0,8},{69,43,3});
	for (int I=-5; I<=5; ++I)
		Ornament(Bead,Brass,{-19*FMath::Cos(I*.28),31*FMath::Sin(I*.28),10},{9,10,12},{0,0,I*6.});
	Ornament(Bead,Brass,{0,0,39},{34,41,48});
	Ornament(Bead,Gold,{-3,0,29},{32,42,6});
	Ornament(Bead,Red,{-19,0,29},{3,6,6});
	for (double S : {-1.,1.})
	{
		Carve(Brass,{1,8*S,25},{-4,28*S,18},17);
		Carve(Brass,{-5,27*S,18},{-15,-5*S,16},12);
		Ornament(Bead,Gold,{-17,-7*S,17},{10,16,7});
		// Four distinct elbow/wrist paths per side fan out behind the ears.
		const FVector Elbows[]={{9,32*S,67},{5,42*S,51},{2,40*S,35},{-6,28*S,31}};
		const FVector Hands[]={{6,37*S,86},{-1,53*S,63},{-8,53*S,39},{-16,36*S,46}};
		for (int I=0; I<4; ++I)
		{
			const FVector E=Elbows[I], H=Hands[I];
			Carve(Brass,{5,12*S,53-I*3.},E,9);
			Carve(Brass,E,H,7.4);
			Ornament(Bead,Gold,FMath::Lerp(E,H,.78),{9,9,8});
			Ornament(Bead,Brass,H,{6,8,11});
			Ornament(Bead,Gold,H+FVector(-2,-3.8*S,0),{4,4,6});
			Ornament(Bead,Red,H+FVector(-3,0,0),{1,3,3});
		}
		for (int I=-1; I<=1; ++I)
			Ornament(Bead,I ? Mango : Gold,{6,(37+4*I)*S,95},{6,6,13},{0,0,I*S*36});
	}
	// Broad fan ears, almond eyes, vermilion tilak, asymmetric tusks, curled trunk.
	Ornament(Bead,Brass,{-5,0,64},{32,38,38});
	for (double S : {-1.,1.})
	{
		Ornament(Bead,Gold,{-3,21*S,65},{10,20,30},{0,0,18*S});
		Ornament(Bead,Brass,{-5,21*S,65},{9,16,25},{0,0,18*S});
		Ornament(Bead,Gold,{-5,25*S,51},{5,6,8});
		Ornament(Bead,Ivory,{-19,8*S,66},{4,8,4},{0,0,10*S});
		Ornament(Bead,Ink,{-20.8,8*S,66},{2,3,3});
		Carve(Ink,{-19,5*S,70},{-16,13*S,71},1.5);
		Carve(Ivory,{-18,9*S,58},{-23,12*S,S<0 ? 49. : 54.},4.5);
	}
	Ornament(Bead,Red,{-20,0,72},{3,3,7});
	const FVector Trunk[]={{-18,0,63},{-23,0,55},{-25,0,45},{-26,4,39},{-26,11,38},{-26,16,43},{-26,15,48}};
	for (int I=0; I<6; ++I) Carve(Brass,Trunk[I],Trunk[I+1],13.-I*1.6);
	for (int I=0; I<5; ++I)
		Ornament(Disc,I%2 ? Brass : Gold,{-4,0,79+I*3.5},{36.-5*I,36.-5*I,5});
	Ornament(Bead,Red,{-22,0,80},{4,7,8});
	Ornament(Bead,Gold,{-4,0,97},{9,9,11});
	// Modak offering opposite a pair of incense sticks and fine smoke curls.
	Ornament(Disc,Gold,{-7,-71,3},{32,32,4});
	for (int I=-1; I<=1; ++I) Ornament(Bead,Ivory,{-8,-71.+I*9,9},{9,9,11});
	Ornament(Disc,Brass,{-7,71,3},{26,26,4});
	Ornament(Bead,Gold,{-7,71,6},{16,16,9});
	for (double S : {-1.,1.})
	{
		FVector Tip(-9,71+7*S,39+4*S);
		Carve(Ink,{-7,71+2*S,7},Tip,1.1);
		Ornament(Bead,Mango,Tip,{1.8,1.8,2});
		FVector Prev=Tip;
		for (int I=1; I<=23; ++I)
		{
			const FVector P=Tip+FVector(-I*.22,3*S*FMath::Sin(I*.45)+I*.25,I*2.5);
			Carve(Silver,Prev,P,1.05-I*.035);
			Prev=P;
		}
	}
	auto* Lamp = NewObject<UPointLightComponent>(this);
	Lamp->SetupAttachment(Root);
	Lamp->SetRelativeLocation(C+Shrine+FVector(-79,-38,101));
	Lamp->SetLightColor(FLinearColor(1.f,.79f,.51f));
	Lamp->SetIntensity(850.f);
	Lamp->SetAttenuationRadius(205.f);
	Lamp->SetCastShadows(false);
	Lamp->RegisterComponent();

	// The dining table doubles as a help desk. Screen faces the sink.
	Add(Box, Red, {0,180,82.2}, {179,48,.4});
	for (int Side : {-1,1})
	{
		Add(Box, Gold, {0,180.+21*Side,82.5}, {179,2,.3});
		for (int D : {-1,1})
		{
			Add(Box, Walnut, {73.*Side,180.+40*D,37}, {6,6,74});
			Add(Box, Walnut, {60.*Side+20*D,240,23}, {4,4,46});
			Add(Box, Walnut, {60.*Side+20*D,280,46}, {4,4,92});
		}
		Add(Box, Teal, {60.*Side,280,82}, {42,4,22});
	}
	Add(Box, Silver, {-41,174,83.5}, {48,31,2});
	for (int Row = 0; Row < 5; ++Row)
		for (int Key = 0; Key < 14; ++Key)
			Add(Box, Ink, {-60.5+Key*3,173.+Row*3,84.7}, {2.7,2.6,.5});
	Add(Box, Ink, {-41,165,84.6}, {14,8,.25});
	const FRotator Tilt(0,0,18);
	auto Lid = [&](double Y, double Z) { return FVector(-41,189,84)+Tilt.RotateVector(FVector(0,Y,Z)); };
	Add(Box, Ink, Lid(0,15), {48,1.6,30}, Tilt);
	Add(Box, Indigo, Lid(-.9,15), {45,.4,27}, Tilt);
	Add(Box, Jade, Lid(-1.2,26), {45,.3,4}, Tilt);
	const FRotator Screen = (Tilt.Quaternion()*FRotator(0,-90,0).Quaternion()).Rotator();
	MakeSign(TEXT("IT SUPPORT"), C+Lid(-1.6,26), Screen, 3.6f, FColor::White);
	MakeSign(TEXT("Python found!"), C+Lid(-1.6,17), Screen, 5.f, FColor(140,255,185));
	MakeSign(TEXT("In the sink."), C+Lid(-1.6,10), Screen, 4.f, FColor(255,185,65));
	Add(Disc, Mint, Lid(1,15), {9,9,1}, {0,0,108});

	// Canvas grocery tote with twin handles and printed tea / snack cartons.
	Add(Box, Ivory, {45,192,105}, {58,29,45});
	Add(Box, Walnut, {45,192,127.6}, {55,26,.4});
	for (int Side : {-1,1})
	{
		for (int D : {-1,1}) Add(Box, Red, {45.+D*14,192.+14*Side,134}, {4,2,18});
		Add(Box, Red, {45,192.+14*Side,143}, {32,2,4});
		Add(Box, Teal, {45,192.+15*Side,106}, {58,1.5,24});
		Add(Box, Mango, {45,192.+15*Side,91}, {58,1.5,4});
		MakeSign(TEXT("Quickie Mart"), C+FVector(45,192+16*Side,106), {0,90.*Side,0}, 8.f, FColor::White);
	}
	for (int I = 0; I < 2; ++I)
	{
		const double X = 26.+I*25;
		Add(Box, I ? Red : Jade, {X,151,98}, {21,13,31});
		Add(Box, Gold, {X,144,106}, {21,1,6});
		MakeSign(TEXT("Quickie Mart"), C+FVector(X,143,106), {0,-90,0}, 3.f, FColor::Black);
		MakeSign(I ? TEXT("SEV") : TEXT("CHAI"), C+FVector(X,143,95), {0,-90,0}, 6.f, FColor::White);
	}
}
