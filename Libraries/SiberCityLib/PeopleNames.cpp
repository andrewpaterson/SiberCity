/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/HashOf.h"
#include "PeopleNames.h"
#include "PeopleTables.h"
#include "TableRows.h"


#define NAME_ORIGINS	6			//Parts that names are shared out in: the world has as many as all that's South African.
#define NAME_PICKS		0x1000193	//Between the numbers of what's picked for one name.


#define NAME_LIST(TABLE)	{TABLE, NUM_ROWS(TABLE)}


//What's picked for a name, each of which has nothing to do with the others.
enum ENamePick
{
	NP_Origin,
	NP_Name,
	NP_Invented,
	NP_Way,
	NP_First,
	NP_Second,
	NP_Before,
};


struct SNameList
{
	const char* const*	paszNames;
	size				uiNames;
};


struct SGivenNames
{
	SNameList	sMen;
	SNameList	sWomen;
	SNameList	sEither;	//Theirs too, and every child's, as nobody knows whether one's a boy or a girl.
};


//From everywhere, as the city's people are.
static const char* const	gaszMenWorld[] =
{
	"Tomas", "Dov", "Omar", "Idris", "Hugo", "Marek", "Elio", "Bao", "Dmitri", "Ivo", "Kofi", "Malik", "Otto", "Viktor",
	"Yusuf", "Cato", "Emil", "Goran", "Igor", "Lars", "Nils", "Pablo", "Stefan", "Tariq", "Zane", "Bruno", "Chidi", "Ezra",
	"Hassan", "Leon", "Niko", "Paolo", "Soren", "Ben", "Dariusz", "Gus", "Hiro", "Jonas", "Joon", "Mateo", "Anton", "Lukas",
	"Andrei", "Diego", "Kenji", "Takeshi", "Wei", "Minh", "Tunde", "Emeka", "Kwame", "Rafael", "Sergei", "Milan", "Jorge",
	"Mehmet", "Karim", "Bilal", "Luca", "Henrik", "Anders", "Pavel", "Janek", "Samir", "Rui",
};
static const char* const	gaszWomenWorld[] =
{
	"Mira", "Ines", "Lena", "Petra", "Yuki", "Farah", "Anya", "Celia", "Esra", "Hana", "Jamila", "Lucia", "Nadia", "Rosa",
	"Tala", "Uma", "Ximena", "Zofia", "Bea", "Dina", "Freya", "Halima", "Keiko", "Mei", "Oksana", "Rania", "Ulla", "Vera",
	"Wanda", "Yara", "Aiko", "Dalia", "Fumi", "Greta", "Imani", "Kira", "Marta", "Olga", "Tess", "Ada", "Cleo", "Eun", "Fatima",
	"Ilse", "Jia", "Amara", "Ngozi", "Adaeze", "Abena", "Linh", "Mai", "Sakura", "Naoko", "Elena", "Sofia", "Camila", "Paloma",
	"Ingrid", "Astrid", "Ewa", "Irina", "Leila", "Samira", "Zeynep", "Elif", "Giulia", "Chiara", "Beatriz",
};
static const char* const	gaszEitherWorld[] =
{
	"Ayo", "Femi", "Jun", "Kaz", "Noor", "Paz", "Quinn", "Rin", "Sami", "Sun", "Wen", "Zola", "Robin", "Sasha", "Akira", "Kai",
	"Mika", "Remi", "Nico", "Ming", "Ariel", "Ife", "Hikaru", "Tao", "Jules", "Noa", "Andrea", "Ola",
};
static const char* const	gaszFamiliesWorld[] =
{
	"Okafor", "Lindqvist", "Tanaka", "Moreau", "Haddad", "Petrov", "Nguyen", "Castellan", "Osei", "Varga", "Kimura", "Rahman",
	"Dvorak", "Silva", "Mbeki", "Larsen", "Chen", "Ferrante", "Yilmaz", "Novak", "Adeyemi", "Bauer", "Cruz", "Demir", "Eriksen",
	"Farouk", "Gallo", "Hoang", "Ibarra", "Jensen", "Kowalski", "Lim", "Mendes", "Nakano", "Olsen", "Pavlov", "Quispe", "Reyes",
	"Sato", "Toure", "Ueda", "Vega", "Walsh", "Xu", "Yamada", "Zhou", "Achebe", "Bergman", "Costa", "Diallo", "Ekholm",
	"Fischer", "Grigore", "Hassani", "Iyer", "Jovanovic", "Khan", "Lopes", "Morita", "Nair", "Orlov", "Park", "Rossi", "Santos",
	"Takeda", "Ulrich", "Voss", "Wojcik", "Yoon", "Zeman", "Abara", "Brandt", "Cho", "Duarte", "Endo", "Fontaine", "Gupta",
	"Horvat", "Ito", "Janssen", "Kaya", "Lund", "Marin", "Nwosu", "Ozturk", "Pham", "Ribeiro", "Saito", "Tran", "Urban",
	"Vasquez", "Weiss", "Yang", "Zielinski", "Amari", "Bose", "Cardoso", "Desai", "Eze", "Fujita", "Abebe", "Bello", "Cisse",
	"Danjuma", "Ekwueme", "Gebre", "Juma", "Kamau", "Keita", "Mensah", "Mutasa", "Ndiaye", "Njoroge", "Odhiambo", "Onyango",
	"Sesay", "Traore", "Banda", "Phiri", "Moyo", "Chikwanha", "Alvarez", "Barbosa", "Delgado", "Fuentes", "Herrera", "Molina",
	"Navarro", "Pereira", "Queiroz", "Rocha", "Salazar", "Teixeira", "Andersson", "Berg", "Dahl", "Holm", "Nygaard", "Virtanen",
	"Korhonen", "Becker", "Hoffmann", "Keller", "Schreiber", "Vogel", "Bianchi", "Conti", "Marino", "Ricci", "Romano", "Ivanov",
	"Kozlov", "Morozov", "Sokolov", "Volkov", "Kaminski", "Nowicki", "Szabo", "Toth", "Horak", "Popescu", "Stoica", "Dimitrov",
	"Aydin", "Celik", "Kaplan", "Sahin", "Aziz", "Khoury", "Mansour", "Najjar", "Rahimi", "Saleh", "Bui", "Dang", "Huynh",
	"Vuong", "Cheung", "Huang", "Liu", "Tang", "Wong", "Zhang", "Hayashi", "Inoue", "Kobayashi", "Matsuda", "Okada", "Watanabe",
	"Choi", "Jung", "Kang", "Seo", "Banerjee", "Chatterjee", "Kapoor", "Mehta", "Sharma",
};


//Zulu, Xhosa, Sotho, Tswana, Tsonga and Venda.
static const char* const	gaszMenAfrican[] =
{
	"Sipho", "Bongani", "Themba", "Mandla", "Sandile", "Sizwe", "Vusi", "Jabulani", "Lunga", "Nkosinathi", "Mthunzi", "Xolani",
	"Siyabonga", "Dumisani", "Sibusiso", "Zakhele", "Mzwandile", "Lindani", "Luthando", "Thembinkosi", "Kabelo", "Thabiso",
	"Teboho", "Tshepo", "Pule", "Katleho", "Thulani", "Phumlani", "Lwazi", "Sabelo", "Mxolisi", "Vuyani", "Monde", "Mduduzi",
	"Tshilidzi", "Rhulani", "Lubanzi",
};
static const char* const	gaszWomenAfrican[] =
{
	"Thandi", "Lindiwe", "Zanele", "Naledi", "Nomsa", "Nokuthula", "Ntombi", "Busisiwe", "Zodwa", "Nomvula", "Thandeka",
	"Sibongile", "Nonhlanhla", "Hlengiwe", "Nomthandazo", "Nandi", "Zinhle", "Bongiwe", "Noluthando", "Nosipho", "Palesa",
	"Dikeledi", "Lerato", "Puleng", "Refilwe", "Kelebogile", "Masego", "Keabetswe", "Nthabiseng", "Mamello", "Nobuhle",
	"Phindile", "Unathi", "Zoleka", "Nomfundo", "Dineo", "Tintswalo",
};
static const char* const	gaszEitherAfrican[] =
{
	"Ayanda", "Andile", "Thando", "Karabo", "Kagiso", "Lesedi", "Katlego", "Lethabo", "Mpho", "Neo", "Khanya", "Nhlanhla",
	"Simphiwe", "Siphesihle", "Luyanda", "Tebogo", "Tumelo", "Boitumelo", "Tshepiso", "Minenhle", "Melokuhle", "Olwethu",
	"Sinethemba", "Amogelang", "Kamogelo", "Reabetswe", "Omphile", "Bokang", "Thato", "Tshegofatso", "Anele", "Lebogang",
};
static const char* const	gaszFamiliesAfrican[] =
{
	"Dlamini", "Nkosi", "Khumalo", "Ndlovu", "Mkhize", "Zulu", "Sithole", "Mthembu", "Ngcobo", "Cele", "Shabalala", "Zwane",
	"Mabaso", "Mahlangu", "Ntuli", "Radebe", "Hadebe", "Gumede", "Mhlongo", "Msimang", "Xaba", "Zondi", "Majola", "Nxumalo",
	"Vilakazi", "Masondo", "Mbatha", "Nene", "Ngubane", "Ndaba", "Mqhayi", "Mtshali", "Qwabe", "Ngcuka", "Booi", "Nyati", "Mda",
	"Magwaza", "Tshabalala", "Molefe", "Mokoena", "Mofokeng", "Motaung", "Moloi", "Molapo", "Mokgosi", "Modise", "Moagi",
	"Seabi", "Setshedi", "Tau", "Masilela", "Maseko", "Mashaba", "Mashile", "Maluleke", "Baloyi", "Chauke", "Hlungwani",
	"Mathebula", "Nkuna", "Ledwaba", "Kekana", "Mogale", "Mabena", "Mphahlele", "Makgoba", "Letsoalo", "Lebese", "Matlala",
	"Mabuza", "Mnisi", "Skosana", "Mudau", "Ravele",
};


//English and Afrikaans.
static const char* const	gaszMenEnglishAndAfrikaans[] =
{
	"Craig", "Gary", "Grant", "Brett", "Wayne", "Shaun", "Dale", "Clive", "Neville", "Trevor", "Rory", "Bryce", "Ryan",
	"Keegan", "Dylan", "Kyle", "Warren", "Darryl", "Glen", "Ross", "Duncan", "Graeme", "Kevin", "Barry", "Desmond", "Errol",
	"Gavin", "Greg", "Dean", "Byron", "Justin", "Jarryd", "Brendan", "Murray", "Deon", "Andre", "Pieter", "Johan", "Riaan",
	"Hennie", "Kobus", "Danie", "Gert", "Schalk", "Francois", "Werner", "Jaco", "Hendrik", "Koos",
};
static const char* const	gaszWomenEnglishAndAfrikaans[] =
{
	"Charlene", "Cheryl", "Bronwyn", "Candice", "Tarryn", "Lauren", "Nicole", "Michelle", "Robyn", "Tracy", "Debbie", "Colleen",
	"Beverley", "Gillian", "Lynette", "Megan", "Caitlin", "Natalie", "Jacqui", "Roxanne", "Chantelle", "Samantha", "Kirsten",
	"Tamsin", "Carmen", "Anneke", "Elsabe", "Marlene", "Riana", "Hannelie", "Annelize", "Ronel", "Elmarie", "Sunette", "Liesl",
	"Karien", "Marietjie",
};
static const char* const	gaszEitherEnglishAndAfrikaans[] =
{
	"Leigh", "Kim", "Kerry", "Jamie", "Jordan", "Casey", "Charlie", "Frankie", "Morgan", "Taylor", "Riley", "Kelly", "Lee",
	"Alex", "Sam", "Ashley", "Jody", "Chris", "Nicky", "Jackie", "Billie", "Dana", "Stevie", "Terry", "Shannon",
};
static const char* const	gaszFamiliesEnglishAndAfrikaans[] =
{
	"van der Merwe", "van Wyk", "van Rooyen", "van Niekerk", "van Zyl", "du Plessis", "du Toit", "du Preez", "le Roux",
	"de Villiers", "de Beer", "Coetzee", "Venter", "Fourie", "Nel", "Swanepoel", "Potgieter", "Erasmus", "Viljoen", "Joubert",
	"Marais", "Lombard", "Oosthuizen", "Pienaar", "Visser", "Vermeulen", "Barnard", "Engelbrecht", "Grobler", "Kruger", "Louw",
	"Naude", "Roux", "Snyman", "Theron", "Terblanche", "Wessels", "Smit", "Swart", "Bezuidenhout", "Labuschagne", "Esterhuizen",
	"Abbott", "Atkinson", "Bailey", "Clarke", "Davies", "Edwards", "Fraser", "Graham", "Harrison", "Hughes", "Mackenzie",
	"Mitchell", "Palmer", "Reynolds", "Robertson", "Stewart", "Thompson", "Turner", "Watson", "Webster",
};


//South African Indians', and the Cape's.
static const char* const	gaszMenIndianAndMalay[] =
{
	"Rajesh", "Sanjay", "Vishal", "Anand", "Kumaran", "Logan", "Pravin", "Suresh", "Nishal", "Yuvan", "Ashwin", "Kreesan",
	"Deshan", "Viren", "Arjun", "Vikram", "Faizel", "Riyaad", "Shafiek", "Moegamat", "Abdul", "Ebrahim", "Igsaan", "Achmat",
	"Ridwaan", "Zaid", "Nazeem", "Tauriq", "Ashraf", "Ismail", "Faried", "Junaid", "Roshan",
};
static const char* const	gaszWomenIndianAndMalay[] =
{
	"Priya", "Gita", "Kavitha", "Priyanka", "Shanthi", "Nirvana", "Yashika", "Vanitha", "Saloshna", "Thirusha", "Anusha",
	"Prenitha", "Kamini", "Devika", "Sarisha", "Lavanya", "Meera", "Radha", "Faiza", "Nadeema", "Shireen", "Zainab", "Aisha",
	"Yasmin", "Rukeya", "Gadija", "Nuraan", "Fadia", "Rashieda", "Soraya", "Mariam", "Zaida", "Latiefa",
};
static const char* const	gaszEitherIndianAndMalay[] =
{
	"Kiran", "Jaya", "Shashi", "Kirti", "Amrit", "Chandra", "Prem", "Sonu", "Iman", "Nasim", "Nur", "Sabah", "Shams", "Ihsaan",
};
static const char* const	gaszFamiliesIndianAndMalay[] =
{
	"Naidoo", "Pillay", "Govender", "Moodley", "Reddy", "Chetty", "Naicker", "Maharaj", "Singh", "Padayachee", "Perumal",
	"Ramsamy", "Moonsamy", "Bhana", "Patel", "Gounden", "Munsamy", "Pather", "Sewpersad", "Ramlall", "Harilal", "Bissessar",
	"Ramdass", "Vather", "Kistnasamy", "Soobramoney", "Maistry", "Govindsamy", "Adams", "Abrahams", "Davids", "Arendse",
	"Isaacs", "Petersen", "Hendricks", "Samaai", "Salie", "Gamiet", "Parker", "Toefy", "Cassiem", "Galant", "Jacobs",
	"Kamaldien", "Allie", "Manie", "Mathews", "Moosa", "Taliep", "Williams", "Solomons", "Jappie", "Jaffer", "Fortuin",
	"Jantjies", "September", "Titus", "Cupido", "Plaatjies", "Fredericks",
};


//In the order of ENameOrigin.
static const SGivenNames	gasGivenNames[] =
{
	{NAME_LIST(gaszMenWorld), NAME_LIST(gaszWomenWorld), NAME_LIST(gaszEitherWorld)},
	{NAME_LIST(gaszMenAfrican), NAME_LIST(gaszWomenAfrican), NAME_LIST(gaszEitherAfrican)},
	{NAME_LIST(gaszMenEnglishAndAfrikaans), NAME_LIST(gaszWomenEnglishAndAfrikaans), NAME_LIST(gaszEitherEnglishAndAfrikaans)},
	{NAME_LIST(gaszMenIndianAndMalay), NAME_LIST(gaszWomenIndianAndMalay), NAME_LIST(gaszEitherIndianAndMalay)},
};
static_assert(NUM_ROWS(gasGivenNames) == NO_Max, "A row for each origin.");


static const SNameList	gasFamilyNames[] =
{
	NAME_LIST(gaszFamiliesWorld),
	NAME_LIST(gaszFamiliesAfrican),
	NAME_LIST(gaszFamiliesEnglishAndAfrikaans),
	NAME_LIST(gaszFamiliesIndianAndMalay),
};
static_assert(NUM_ROWS(gasFamilyNames) == NO_Max, "A row for each origin.");


//Halves of names that nobody has, but somebody might.
const char* const	gaszEnglishHalves[ENGLISH_HALVES] =
{
	"Alder", "Black", "Brad", "Brook", "Cald", "Clay", "Crom", "Dun", "Fair", "Green", "Hart", "Hather", "Kings",
	"Lang", "Mar", "Mill", "Nor", "Pem", "Rad", "Rock", "Stan", "Thorn", "Wake", "Whit", "Win",
};
static const char* const	gaszEnglishEndings[] =
{
	"field", "ley", "ton", "worth", "combe", "well", "bury", "wood", "shaw", "more", "ridge", "stone", "by",
};
static const char* const	gaszAfrikaansHalves[] =
{
	"Brand", "Bles", "Breden", "Coet", "Drey", "Ester", "Grob", "Haas", "Klop", "Kruger", "Lab", "Lande", "Mal", "Nel", "Olden",
	"Pretor", "Roos", "Scheep", "Stey", "Swane", "Steen", "Vil", "Wessel", "Zee",
};
static const char* const	gaszAfrikaansEndings[] =
{
	"berg", "kamp", "man", "burg", "huizen", "veld", "horst", "bosch", "wyk", "broek", "stad", "haven", "dal",
};
static const char* const	gaszBefore[] = { "van ", "van der ", "du ", "de " };


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static uint32 PickOfName(uint32 uiNumber, ENamePick ePick) { return HashMix32(HashMix32(uiNumber) + (uint32)ePick * NAME_PICKS); }
static const char* PickFrom(const SNameList* psList, uint32 uiPick) { return psList->paszNames[uiPick % psList->uiNames]; }


//////////////////////////////////////////////////////////////////////////
//
// As many are from the world as from South Africa, and of those a third each.
//
//////////////////////////////////////////////////////////////////////////
ENameOrigin GetNameOrigin(uint32 uiNumber)
{
	uint32	uiPart;

	uiPart = PickOfName(uiNumber, NP_Origin) % NAME_ORIGINS;
	return (uiPart < NAME_ORIGINS / 2) ? NO_World : (ENameOrigin)(NO_African + uiPart - NAME_ORIGINS / 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Any number has one, and a number's is always the same for somebody of that build.  Whoever's neither a man nor a woman has one that
// suits both.
//
//////////////////////////////////////////////////////////////////////////
const char* GetGivenName(uint32 uiNumber, uint8 uiBuild)
{
	const SGivenNames*	psNames;
	const SNameList*	psOwn;
	uint32				uiPick;

	psNames = &gasGivenNames[GetNameOrigin(uiNumber)];
	uiPick = PickOfName(uiNumber, NP_Name);
	if ((uiBuild != PB_Man) && (uiBuild != PB_Woman))
	{
		return PickFrom(&psNames->sEither, uiPick);
	}
	psOwn = (uiBuild == PB_Man) ? &psNames->sMen : &psNames->sWomen;
	uiPick %= (uint32)(psOwn->uiNames + psNames->sEither.uiNames);
	return (uiPick < psOwn->uiNames) ? psOwn->paszNames[uiPick] : psNames->sEither.paszNames[uiPick - psOwn->uiNames];
}


//////////////////////////////////////////////////////////////////////////
//
// In one word.  A letter that both have where they meet is there once.
//
//////////////////////////////////////////////////////////////////////////
void AppendHalves(CChars* pszDest, const char* szFirst, const char* szSecond)
{
	pszDest->Append(szFirst);
	pszDest->Append(pszDest->EndsWith(szSecond[0]) ? &szSecond[1] : szSecond);
}


//////////////////////////////////////////////////////////////////////////
//
// Half are English, and the rest Afrikaans, or both.
//
//////////////////////////////////////////////////////////////////////////
static void AppendInvented(CChars* pszDest, uint32 uiNumber)
{
	uint32	uiWay;
	uint32	uiFirst;
	uint32	uiSecond;

	uiWay = PickOfName(uiNumber, NP_Way) % 100;
	uiFirst = PickOfName(uiNumber, NP_First);
	uiSecond = PickOfName(uiNumber, NP_Second);
	if (uiWay < 50)
	{
		AppendHalves(pszDest, gaszEnglishHalves[uiFirst % ENGLISH_HALVES], gaszEnglishEndings[uiSecond % NUM_ROWS(gaszEnglishEndings)]);
		return;
	}
	if (uiWay < 65)
	{
		AppendHalves(pszDest, gaszAfrikaansHalves[uiFirst % NUM_ROWS(gaszAfrikaansHalves)], gaszEnglishEndings[uiSecond % NUM_ROWS(gaszEnglishEndings)]);
		return;
	}
	if (uiWay < 75)
	{
		pszDest->Append(gaszBefore[PickOfName(uiNumber, NP_Before) % NUM_ROWS(gaszBefore)]);
	}
	AppendHalves(pszDest, gaszAfrikaansHalves[uiFirst % NUM_ROWS(gaszAfrikaansHalves)], gaszAfrikaansEndings[uiSecond % NUM_ROWS(gaszAfrikaansEndings)]);
}


//////////////////////////////////////////////////////////////////////////
//
// As it's written after a given name, such as "van Wyk".  Half of the English and Afrikaans ones are invented.
//
//////////////////////////////////////////////////////////////////////////
void AppendFamilyName(CChars* pszDest, uint32 uiNumber)
{
	ENameOrigin	eOrigin;

	eOrigin = GetNameOrigin(uiNumber);
	if ((eOrigin == NO_EnglishAndAfrikaans) && (PickOfName(uiNumber, NP_Invented) % 2 == 0))
	{
		AppendInvented(pszDest, uiNumber);
		return;
	}
	pszDest->Append(PickFrom(&gasFamilyNames[eOrigin], PickOfName(uiNumber, NP_Name)));
}

