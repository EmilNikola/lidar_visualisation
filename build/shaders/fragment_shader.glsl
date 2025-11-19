#version 330 core
out vec4 FragColor; # jako output je 4x1 vektor s informacemi o textuře, RGBA formát

in vec2 TexCoord; # jako input beru tento 2x1 vektor z vertex shaderu

uniform sampler2D texture; # 'uniform sampler2D' je typ proměnné která mi umožní se dostat k textuř 

void main()
{
    FragColor = texture(texture, TexCoord);  # na základě textury a souřadnic které korespondují k ploše toho na co ji nanáším vytvořím finální barvu
}

# fragment shadery taky fungují všechny téměř na stejném principu