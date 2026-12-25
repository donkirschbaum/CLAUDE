// Referenzliste: bekannte House-/Club-Tracks mit praegenden Vocals. Nur Titel und Namen, keine Texte, kein Audio.
// Aus dem Gedaechtnis zusammengestellt - vor Veroeffentlichung/Clearing gegenpruefen. Format: Titel|Act|Stimme
const TRACKS = `Can You Feel It (MLK Mix)|Mr. Fingers|Dr. Martin Luther King Jr. (Rede-Sample)
My House|Rhythm Controll|Chuck Roberts
Love Can't Turn Around|Farley "Jackmaster" Funk|Darryl Pandy
Move Your Body|Marshall Jefferson|Curtis McClain
Your Love|Frankie Knuckles|Jamie Principle
Baby Wants to Ride|Frankie Knuckles|Jamie Principle
Tears|Frankie Knuckles pres. Satoshi Tomiie|Robert Owens
Bring Down the Walls|Fingers Inc.|Robert Owens
Mystery of Love|Fingers Inc.|Robert Owens
I'll Be Your Friend|Robert Owens|Robert Owens
Jack Your Body|Steve 'Silk' Hurley|Steve Hurley
Promised Land|Joe Smooth|Anthony Thomas
Someday|Ce Ce Rogers|Ce Ce Rogers
Break 4 Love|Raze|Keith Thompson
Big Fun|Inner City|Paris Grey
Good Life|Inner City|Paris Grey
Ride on Time|Black Box|Loleatta Holloway (Sample)
Gypsy Woman (She's Homeless)|Crystal Waters|Crystal Waters
100% Pure Love|Crystal Waters|Crystal Waters
Show Me Love|Robin S.|Robin S.
Luv 4 Luv|Robin S.|Robin S.
Finally|CeCe Peniston|CeCe Peniston
We Got a Love Thang|CeCe Peniston|CeCe Peniston
Gonna Make You Sweat|C+C Music Factory|Martha Wash, Freedom Williams
Everybody Everybody|Black Box|Martha Wash
Carry On|Martha Wash|Martha Wash
Deep Inside|Hardrive|Barbara Tucker (Sample)
Beautiful People|Barbara Tucker|Barbara Tucker
The Pressure|Sounds of Blackness|Ann Nesby
Push the Feeling On|Nightcrawlers|John Reid
The Bomb!|The Bucketheads|Chicago-Sample
Rhythm Is a Dancer|Snap!|Thea Austin
Pride (A Deeper Love)|C+C Music Factory / Clivillés & Cole|Deborah Cooper
A Deeper Love|Aretha Franklin|Aretha Franklin
Let Me Show You|K-Klass|Bobbi Depasois
Where Love Lives|Alison Limerick|Alison Limerick
Sweet Harmony|Liquid|CeCe Rogers (Sample)
I Luv U Baby|The Original|Everett Bradley
Missing (Todd Terry Remix)|Everything but the Girl|Tracey Thorn
Professional Widow (Armand's Remix)|Tori Amos|Tori Amos
You Don't Know Me|Armand van Helden|Duane Harden
Flowerz|Armand van Helden|Roland Clark
I Get Deep|Roland Clark|Roland Clark
Free|Ultra Naté|Ultra Naté
Found a Cure|Ultra Naté|Ultra Naté
To Be in Love|MAW feat. India|India
I Can't Get No Sleep|MAW feat. India|India
Runaway|Nuyorican Soul feat. India|India
Music Sounds Better with You|Stardust|Benjamin Diamond
Sing It Back|Moloko|Róisín Murphy
Lady (Hear Me Tonight)|Modjo|Yann Destagnol
One More Time|Daft Punk|Romanthony
Around the World|Daft Punk|Vocoder-Vocal
King of My Castle|Wamdue Project|Gaelle Adisson
Shout to the Top|Fire Island feat. Loleatta Holloway|Loleatta Holloway
Red Alert|Basement Jaxx|Blu James
At Night|Shakedown|Terra Deva
Starlight|The Supermen Lovers|Mani Hoffman
Believe|Ministers de la Funk|Jocelyn Brown
Horny|Mousse T. vs. Hot 'n' Juicy|Inaya Davis, Emma Lanford
Love Sensation|Loleatta Holloway|Loleatta Holloway
It's Alright, I Feel It!|Nuyorican Soul feat. Jocelyn Brown|Jocelyn Brown
You Make Me Feel (Mighty Real)|Byron Stingily|Byron Stingily
Get Up (Everybody)|Byron Stingily|Byron Stingily
Sinnerman (Felix da Housecat Remix)|Nina Simone|Nina Simone
See-Line Woman (MAW Remix)|Nina Simone|Nina Simone
Silver Screen Shower Scene|Felix da Housecat|Miss Kittin
Brighter Days|Cajmere|Dajaé
La La Land|Green Velvet|Green Velvet
Follow Me|Aly-Us|Aly-Us
Hideaway|De'Lacy|Rainie Lassiter
The Weekend|Michael Gray|Shena
Put 'Em High|StoneBridge|Therese
Call on Me|Eric Prydz|Steve Winwood (neu eingesungen)
Lola's Theme|Shapeshifters|Cookie
Flashdance|Deep Dish|Anousheh Khalili
Say Hello|Deep Dish|Anousheh Khalili
Love Generation|Bob Sinclar|Gary Pine
World, Hold On|Bob Sinclar|Steve Edwards
Hey Hey|Dennis Ferrer|Shingai Shoniwa
Latch|Disclosure|Sam Smith
Losing It|FISHER|FISHER
Cola|CamelPhat & Elderbrook|Elderbrook
Gabriel|Roy Davis Jr. feat. Peven Everett|Peven Everett
Never Enough|Boris Dlugosch feat. Róisín Murphy|Róisín Murphy
Spin Spin Sugar (Armand's Mix)|Sneaker Pimps|Kelli Ali
Closer Than Close|Rosie Gaines|Rosie Gaines
Don't Call Me Baby|Madison Avenue|Cheyne Coates
Devotion|Ten City|Byron Stingily
That's the Way Love Is|Ten City|Byron Stingily
Ain't Nobody Better|Inner City|Paris Grey
Let the Music Use You|The Night Writers|Ricky Dillard
Groovejet (If This Ain't Love)|Spiller|Sophie Ellis-Bextor
Drop the Pressure|Mylo|Verfremdete Vocals
Finally|Kings of Tomorrow feat. Julie McKnight|Julie McKnight
Another Chance|Roger Sanchez|Sample-Vocal
Satisfaction|Benny Benassi|Computerstimme
Blind|Hercules & Love Affair|ANOHNI
Rapture|iiO|Nadia Ali
Touch Me|Rui da Silva feat. Cassandra|Cassandra Fox`.split('\n').map(l=>l.split('|'));
