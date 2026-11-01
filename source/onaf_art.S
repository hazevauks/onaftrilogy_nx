/* onaf_art.S -- the picker's covers, built in: art/onafN.rgba, 320x480 RGBA
 * each (made from art/onafN.jpg). MIT.
 */
  .section .rodata
  .balign 4
  .global onaf_art1, onaf_art2, onaf_art3
onaf_art1:
  .incbin "art/onaf1.rgba"
onaf_art2:
  .incbin "art/onaf2.rgba"
onaf_art3:
  .incbin "art/onaf3.rgba"
