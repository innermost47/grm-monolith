# Interchangeable plucking tools

Select the Pluck exciter and open **Pluck** in the module header.
Classic retains the historical push and release. The other tools retain
the force, velocity and hardness-dependent push. The tip determines the
release. Pick a tool on any body. Only a string responds to the contact
width. Free length changes the exposed span of a pick or wire. A longer
span releases more slowly. The next pluck uses the new tip.

## Inputs and uncertainty

| Tool | Model input | Origin |
| --- | --- | --- |
| Mizrab | Steel wire, 0.82 mm diameter | [Sitar Factory](https://www.sitarfactory.be/2007/how-to-make-a-mizrab-in-one-minute/) |
| Nylon pick | 0.73 mm sheet | [Dunlop Nylon Standard gauge](https://www.bax-shop.co.uk/plectrums/dunlop-nylon-standard-0-73mm-plectrum-grey) |
| Fingernail | 0.5 g and 3000 N/m | Lower mass and upper stiffness from the ranges proposed by [Cuzzucoli and Lombardo](https://www.cglib.org/wp-content/uploads/cglib.org/Musicology/Physical%20model%20of%20the%20plucking%20process%20in%20the%20classical%20guitar.pdf#page=3) |
| Finger pad | Same effective mass, inverse stiffness from 1.5 ms roll-off | Existing soft endpoint of Monolith, a design constraint. The result is an equivalent spring for this pulse. |
| Coconut java | 2.5 mm shell, 1 mm edge | The sarod is played with a triangle of polished coconut shell, the [java](https://en.wikipedia.org/wiki/Sarod). Thickness of a [sarod pick made of ebony](https://www.walmart.com/ip/John-Pearse-Guitar-Picks-Sarod-3-Pack-Ebony-Black-2-5mm/1746841266), 3 mm where it is held for [one of shell](https://reverb.com/item/39835269-coconut-palm-shell-guitar-pick-handmade-acoustic-specialty-wood-exotic-plectrum-6-pack-new). No size of a traditional java was found, and the edge it is thinned to is an estimate. Density and stiffness: [Ganou Koungang et al.](https://doi.org/10.1088/2053-1591/abbebb) |
| Glass, brass, Mylar | 0.73 mm glass or brass, 0.125 mm PET | Virtual designs using the existing MaterialLibrary |

MaterialLibrary supplies density and Young's modulus, including generic
PA 6,6 for the nylon design. Exact grades, support conditions and contact
patches of individual products are unknown. The mizrab is represented by
one equivalent exposed wire. Finger mounting and multiple branches are
outside this approximation. The beam width of 10 mm and spans of 5, 10
and 20 mm are explicit design choices. A quarter period describes a
free elastic return. Measured sliding and detachment would be needed to
identify player-specific grip, friction and release.

## Network and audio

For area A and second moment I the GRM solves tip stiffness k = 3EI/L³,
effective mass m = (33/140)ρAL and release time t²k/m = π²/4. The mass
factor follows by integrating the squared static cantilever deflection
[x²(3−x)/2]² for normalized position 0…1. A round wire has I/A = d²/16,
a blade I/A = d²/12. The finger uses the same oscillator equation with
the two specified constraints. A failed solve rejects the model.

The restoring force follows a cosine down to its first zero. Sample
averaging integrates the final fractional interval exactly. With peak
F the release impulse must equal 2Ft/π at every sample rate. The
regression checks all eight tools at 44.1, 48 and 96 kHz.

The width constraint defaults to gauge, the edge for the java, 10 mm for the pad or 1 mm for
the nail. An override allows 1, 5, 10 or 20 mm. These are exploratory
uniform loads. [Force reconstruction study](https://pubs.aip.org/asa/jasa/article/160/5/4344/3409072/Inverse-method-for-reconstructing-string-plucking)
discusses why the effective width can differ from the physical width.
The string integrates each mode over the selected contact using the
same sinc factor as the piano hammer, clipped symmetrically at a support.
Only the temporal force transfers to other geometries.

## Listening comparison

Valse benchmark, 1,147 notes at 48 kHz, sitar with reference jawari,
10 mm free span and automatic contact. The local montage matches RMS
over seconds 57–62 in table order. Classic uses the preceding JAWARI
control. Measurements precede listening gain.

| `--string-profile` | RMS dBFS | Above 2 kHz dB | Listening gain dB |
| --- | ---: | ---: | ---: |
| sitar | −39.18 | −14.34 | +23.225 |
| sitar-mizrab | −38.25 | −12.17 | +21.673 |
| sitar-nylon | −38.39 | −12.62 | +22.109 |
| sitar-pad | −42.95 | −15.93 | +26.604 |
| sitar-film | −40.35 | −14.77 | +24.381 |

Other supported profiles are sitar-nail, sitar-glass and sitar-brass.
